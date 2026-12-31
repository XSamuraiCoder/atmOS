/* atmOS installer: a C port of TIpy-asm's (ti84asm/installer/installer.py).
 *
 * The OS only runs apps signed by TI, so atmOS ships as AppVars (ATMOS0, ATMOS1, ...) and this
 * program writes them into flash as an app. Run over an installed copy, it replaces it (as atmOS 1's
 * installer did) or deletes it. Its screens use the
 * app's own sky and font. The flash routines
 * (app.s, flash.s, ports.s) are CE-Programming/app_tools' installer code; see UPSTREAM.txt. */
#include <fileioc.h>
#include <fontlibc.h>
#include <graphx.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <ti/getcsc.h>
#include <ti/screen.h>
#include <ti/vars.h>
#include <sys/timers.h>
#include "app.h"
#include "flash.h"
#include "ports.h"
#include "../../src/atmos.h"

#define APP_NAME    "atmOS"
#define PREFIX      "ATMOS"
#define MAX_APPVARS 9
#define SIZE_BYTES  3
#define HEADER_NAME (256 + 3)           /* where the first AppVar holds the app's name */

enum { SUCCESS, ALREADY_INSTALLED, MISSING_VAR, PORT_SETUP_FAILED, NO_SPACE, REPLACE_FAILED,
       RUN_AGAIN };      /* the old copy is gone; its space is freed on exit: run once more */

static struct { uint8_t *data; unsigned size, offset; } part[MAX_APPVARS];
static void *installed_at;              /* where install() wrote the app */

/* ---------- screens: GraphX is on only while one is up, never while files or flash are used ---------- */
static const uint8_t font_data[] = {
#include "../../src/font.inc"
};

settings_t cfg = { LOOK_DYNAMIC, 0, 0, 0 };

static void say(const char *s, int y, uint8_t color)        /* centred */
{
    fontlib_SetColors(color, 0);
    fontlib_SetCursorPosition((320 - fontlib_GetStringWidth(s)) / 2, (uint8_t)y);
    fontlib_DrawString(s);
}

static void box(int x, int y, int w, int h, uint8_t color)
{
    gfx_SetColor(color);
    gfx_FillRectangle(x + 6, y, w - 12, h);
    gfx_FillRectangle(x, y + 6, w, h - 12);
    gfx_FillCircle(x + 6, y + 6, 6);
    gfx_FillCircle(x + w - 7, y + 6, 6);
    gfx_FillCircle(x + 6, y + h - 7, 6);
    gfx_FillCircle(x + w - 7, y + h - 7, 6);
}

static void begin_screen(void)
{
    gfx_Begin();
    gfx_SetDrawBuffer();
    fontlib_SetFont((const fontlib_font_t *)font_data, 0);
    fontlib_SetWindowFullScreen();
    fontlib_SetTransparency(true);
    fontlib_SetNewlineOptions(0);
    sky_setup();
}

static void end_screen(void)
{
    memset(gfx_vram, 0, GFX_LCD_WIDTH * GFX_LCD_HEIGHT * 2);
    gfx_End();
}

static void card_screen(const char *title, const char *first, const char *second)
{
    sky_colors();
    sky_draw(0, 240);
    say("atmOS", 16, PAL_SKY);
    box(30, 40, 260, 180, PAL_CARD);
    say(title, 56, PAL_INK);
    say(first, 80, PAL_SOFT);
    say(second, 96, PAL_SOFT);
}

static void choice(int y, const char *label, bool on)
{
    box(50, y, 220, 24, on ? PAL_SUN : PAL_CARD);
    say(label, y + 6, on ? PAL_ON_SUN : PAL_INK);
}

static sk_key_t wait_for_key(void)
{
    sk_key_t key;
    while (os_GetCSC()) {}
    while (!(key = os_GetCSC())) {}
    return key;
}

/* a card with up to two buttons: the one picked, or -1 for Clear */
static int ask(const char *title, const char *first, const char *second, const char *a,
               const char *b)
{
    int at = 0;
    sk_key_t key;

    begin_screen();
    for (;;) {
        card_screen(title, first, second);
        if (b) {
            choice(130, a, at == 0);
            choice(162, b, at == 1);
        } else {
            choice(162, a, true);
        }
        gfx_SwapDraw();
        key = wait_for_key();
        if (b && (key == sk_Up || key == sk_Down)) at ^= 1;
        if (key == sk_Enter || key == sk_2nd) break;
        if (key == sk_Clear) { at = -1; break; }
    }
    end_screen();
    return at;
}

/* colors and clock, chosen before installing; false for Clear */
static bool setup(void)
{
    static const char *const looks[] = { "Colors: follow the sun", "Colors: light",
                                         "Colors: dark" };
    int at = 2;                                     /* on "Install": Enter just installs */
    sk_key_t key;
    bool go = false;

    begin_screen();
    for (;;) {
        card_screen("Set it up", "Up and down pick a line.", "Left and right change it.");
        choice(122, looks[cfg.look], at == 0);
        choice(150, cfg.clock24 ? "Clock: 24-hour" : "Clock: 12-hour", at == 1);
        choice(184, "Install", at == 2);
        gfx_SwapDraw();
        key = wait_for_key();
        if (key == sk_Up) at = (at + 2) % 3;
        else if (key == sk_Down) at = (at + 1) % 3;
        else if (key == sk_Clear) break;
        else if (at == 2 && (key == sk_Enter || key == sk_2nd)) { go = true; break; }
        else if (at == 0 && (key == sk_Left || key == sk_Right || key == sk_Enter))
            cfg.look = (uint8_t)((cfg.look + (key == sk_Left ? 2 : 1)) % 3);
        else if (at == 1 && (key == sk_Left || key == sk_Right || key == sk_Enter))
            cfg.clock24 ^= 1;
    }
    end_screen();
    return go;
}

static void show_installing(void)
{
    begin_screen();
    card_screen("Installing", "This can take a while.", "Do not reset the calculator.");
    gfx_SwapDraw();
    delay(400);
    end_screen();
}

static void appvar_name(char *name, unsigned i)
{
    sprintf(name, PREFIX "%u", i);
}

/* The AppVar's size word, wherever it lies (RAM or archive), or NULL */
static uint8_t *appvar_data(unsigned i)
{
    char name[10];
    void *data;
    uint8_t *d;

    appvar_name(name, i);
    if (!os_ChkFindSym(OS_TYPE_APPVAR, name, NULL, &data)) return NULL;
    d = data;
    if (d < os_RamStart) d += 10 + strlen(name);        /* archived: past the flash header */
    return d;
}

/* Every variable in the flash about to be erased must be one of our own AppVars, and far
 * enough up that it has been copied before its page goes */
static bool check_variable_overlaps(const uint8_t *app_start)
{
    uint8_t first_erased_page = ADDR_TO_PAGE(app_start) - 1;
    void *entry = os_GetSymTablePtr();
    uint24_t type, length;
    char name[9];
    void *data;

    while ((entry = os_NextSymEntry(entry, &type, &length, name, &data)) != NULL) {
        uint8_t page;
        bool ours = false;
        unsigned i;

        if (data >= (void *)os_RamStart) continue;
        page = ADDR_TO_PAGE(data);
        if (page < first_erased_page) continue;
        for (i = 0; i < MAX_APPVARS; i++) {
            char mine[10];
            appvar_name(mine, i);
            if (strlen(mine) == length && !strncmp(name, mine, length)) {
                if (page >= ADDR_TO_PAGE(app_start + APPVAR_SPLIT_SIZE * i)) return false;
                ours = true;
                break;
            }
        }
        if (!ours) return false;
    }
    return true;
}

static int install(bool replacing)
{
    bool installed;
    uint24_t app_size = 0;
    uint8_t *app_end, *app_start, *written;
    bool wrote_size = false;
    int last = 0, current;
    uint8_t page;

    if (port_setup()) return PORT_SETUP_FAILED;

    for (;;) {
        uint8_t *data;
        if (last >= MAX_APPVARS) return MISSING_VAR;
        data = appvar_data((unsigned)last);
        if (!data) return MISSING_VAR;
        part[last].size = *(uint16_t *)data;
        part[last].data = data + 2;
        part[last].offset = app_size;
        app_size += part[last].size;
        /* a short part is the last one (sizes can be a few bytes off the split value) */
        if (part[last].size + 50 < APPVAR_SPLIT_SIZE || !appvar_data((unsigned)last + 1)) break;
        last++;
    }

    /* the app's size is stored at the end of the app in flash */
    part[last].size += SIZE_BYTES;
    app_end = find_last_app();
    app_start = app_end - app_size - SIZE_BYTES;
    /* FindAppUp's walk skips deleted apps. A deleted copy keeps its flash until the archive is
     * garbage collected, so the new one goes below every app; room is checked BEFORE the old copy
     * is deleted, and atmOS is never removed unless the user chose to replace it. */
    installed = find_app(APP_NAME) != NULL;
    if (installed && !replacing) return ALREADY_INSTALLED;
    if (!check_variable_overlaps(app_start)) {
        if (installed) return delete_app(APP_NAME) ? RUN_AGAIN : REPLACE_FAILED;
        return NO_SPACE;
    }
    if (installed && !delete_app(APP_NAME)) return REPLACE_FAILED;

    show_installing();
    if (port_setup()) return PORT_SETUP_FAILED;     /* again: the screen reuses that memory */

    written = app_end;
    current = last;
    for (page = ADDR_TO_PAGE(app_end); page >= ADDR_TO_PAGE(app_start) && current >= 0; page--) {
        uint8_t *page_start = PAGE_TO_ADDR(page);
        while (written > page_start && current >= 0) {
            uint8_t *segment = app_start + part[current].offset;
            uint8_t *end = segment + part[current].size;
            uint8_t *start = segment > page_start ? segment : page_start;
            uint8_t *source = part[current].data + (start - segment);

            if (end > (uint8_t *)PAGE_TO_ADDR(page + 1)) end = PAGE_TO_ADDR(page + 1);
            if (!wrote_size) {
                flash_write(start, source, (size_t)(end - start) - SIZE_BYTES);
                flash_write(end - SIZE_BYTES, &app_size, SIZE_BYTES);
                wrote_size = true;
            } else {
                flash_write(start, source, (size_t)(end - start));
            }
            written = start;
            if (start == segment) current--;
        }
        flash_erase(page - 1);
    }
    fix_relocations(app_start);
    installed_at = app_start;
    return SUCCESS;
}

static void save_settings(void)
{
    uint8_t h = ti_Open("ATM2SET", "w");
    if (!h) return;
    ti_Write(&cfg, sizeof cfg, 1, h);
    ti_Close(h);
}

int main(int argc, char **argv)
{
    int error;
    unsigned i;
    uint8_t h;
    bool replacing = false;
    (void)argc;

    h = ti_Open("ATM2SET", "r");                    /* kept choices from before */
    if (h) {
        settings_t old = cfg;
        if (ti_Read(&old, 1, sizeof old, h) >= 3 && old.look <= LOOK_DARK && old.clock24 < 2 && old.stock < 2)
            cfg = old;
        ti_Close(h);
    }

    if (find_app(APP_NAME)) {
        int what = ask("atmOS is installed", "Your notes and settings", "are kept either way.",
                       "Replace with this one", "Delete atmOS");
        if (what == 1) {
            if (delete_app(APP_NAME))
                ask("Deleted", "Your notes and settings are kept.", "Run again to reinstall.",
                    "OK", NULL);
            else
                ask("Could not delete", "Delete atmOS from the", "memory menu instead.",
                    "OK", NULL);
        }
        if (what != 0) { os_ClrHome(); return 0; }
        replacing = true;
    } else if (!setup()) {                          /* only a first install is set up */
        os_ClrHome();
        return 0;
    }

    error = install(replacing);
    if (error == SUCCESS) {
        if (!replacing) save_settings();
        if (ask(replacing ? "Updated" : "Installed", "Remove the installer files?",
                "atmOS opens next.", "Remove them", "Keep them") == 0) {
            for (i = 0; i < MAX_APPVARS; i++) {
                char name[10];
                appvar_name(name, i);
                ti_Delete(name);            /* a number that does not exist is left alone */
            }
            delete_var(argv[0], OS_TYPE_PRGM);
        }
        while (os_GetCSC()) {}          /* the key that answered is not for atmOS */
        open_app(installed_at);
    } else if (error == RUN_AGAIN) {
        ask("Almost there", "The old copy is removed.", "Run this installer again.", "OK", NULL);
    } else if (error == REPLACE_FAILED) {
        ask("Not updated", "Delete atmOS from the", "memory menu first.", "OK", NULL);
    } else if (error == MISSING_VAR) {
        ask("Not installed", "A part is missing.", "Send every atmOS .8xv file.", "OK", NULL);
    } else if (error == PORT_SETUP_FAILED) {
        ask("Not installed", "This OS version is", "not supported.", "OK", NULL);
    } else if (error == NO_SPACE) {
        ask("Not installed", "Not enough archive space.", "Run GarbageCollect.", "OK", NULL);
    } else {
        ask("Already installed", "Run again to delete it.", "", "OK", NULL);
    }
    os_ClrHome();
    return 0;
}
