/* atmOS 2 - a Flash App. The home screen (the sky, and a dock that tucks away), the pointer and
 * the loop. The arrows move the
 * pointer, Enter or 2nd clicks, a digit opens an app, Clear goes back.
 *
 * The back buffer holds the screen without the pointer. Moving the pointer copies the patch it
 * was on from there and draws it at its new place, so it costs the same whatever is behind. */
#include <fileioc.h>
#include <fontlibc.h>
#include <graphx.h>
#include <keypadc.h>
#include <libload.h>
#include <stdlib.h>
#include <string.h>
#include <sys/power.h>
#include <sys/rtc.h>
#include <sys/timers.h>
#include <sys/util.h>
#include <ti/getcsc.h>
#include <ti/screen.h>
#include <ti/vars.h>
#include "art.h"
#include "atmos.h"
#include "plugins.h"
#include "program_kind.h"

#define SETTINGS_VAR "ATM2SET"

static const uint8_t font_data[] = {
#include "font.inc"
};

settings_t cfg = { LOOK_DYNAMIC, 0, 0, 0 };

static const app_t *const builtin[] = { &files_app, &notes_app, &settings_app };
#define BUILTINS 3

static const app_t *app;                /* NULL = home */
static int current = -1;                /* its place in the dock */
static int app_count = BUILTINS;        /* and the app plugins */
static int hover = -1;                  /* what the pointer is over: dock icon or app item */
int px = 160, py = 120;

void asm_oslaunch_install(void);        /* prgm and Asm( from the home screen run through us */
void asm_osSizeMenu_install(void);      /* clock, sizes and icons in the OS */
void asm_runProgram_run(const char *name, uint8_t var_type, uint8_t program_kind,
                        const void *preferences) __attribute__((noreturn));
void shell_call_on_stack(void (*fn)(void), void *stack_top);    /* stack.s */

#define DOCK_W   (app_count * 36 + 24)
#define DOCK_X   ((320 - DOCK_W) / 2)
#define DOCK_H   32
#define DOCK_UP  204                    /* where the dock stands, */
#define DOCK_DOWN 240                   /* and where it goes when it tucks away in an app */
#define ICON_X(i) (DOCK_X + 18 + (i) * 36)
#define ICON_W   24
#define BAND_Y   178                    /* everything the dock and its name can cover */
#define TOP_H    28                     /* the rows above the window */
#define CLOSE_X  290                    /* a window's close button, in its title bar */
static uint8_t keys[8], was[8];
static bool running;
static int battery;                     /* reading it is slow, so it is read now and then */
static int dock_y = DOCK_UP;            /* slides between DOCK_DOWN and DOCK_UP */
static int docked = -1;                 /* dock icon under the pointer */

/* ---------- drawing ---------- */
static uint8_t rise;                    /* rows from a glyph's top to where capitals start */

void ui_font(int which)
{
    const fontlib_font_t *f = which ? font_load(which - 1) : NULL;
    if (!f || !fontlib_SetFont(f, 0)) {
        f = (const fontlib_font_t *)font_data;
        fontlib_SetFont(f, 0);
    }
    rise = f->cap_height;
}

void text(const char *s, int x, int y, uint8_t color)
{
    fontlib_SetColors(color, 0);
    fontlib_SetCursorPosition((unsigned)x, (uint8_t)(y - rise));
    fontlib_DrawString(s);
}

int text_width(const char *s)
{
    return (int)fontlib_GetStringWidth(s);
}

void text_right(const char *s, int right, int y, uint8_t color)
{
    text(s, right - text_width(s), y, color);
}

uint8_t row(int y, int x, int w, int h, bool is_selected)
{
    if (!is_selected) return PAL_INK;
    gfx_SetColor(PAL_SUN);                          /* a bar with its corners nipped */
    gfx_FillRectangle(x + 2, y, w - 4, h);
    gfx_FillRectangle(x, y + 2, w, h - 4);
    return PAL_ON_SUN;
}

static void erase_pointer(void);

static void rounded(int x, int y, int w, int h, uint8_t color)
{
    gfx_SetColor(color);
    gfx_FillRectangle(x + 6, y, w - 12, h);
    gfx_FillRectangle(x, y + 6, w, h - 12);
    gfx_FillCircle(x + 6, y + 6, 6);
    gfx_FillCircle(x + w - 7, y + 6, 6);
    gfx_FillCircle(x + 6, y + h - 7, 6);
    gfx_FillCircle(x + w - 7, y + h - 7, 6);
}

void card(int x, int y, int w, int h)
{
    rounded(x, y, w, h, PAL_CARD);
}

bool over(int x, int y, int w, int h)
{
    return px >= x && px < x + w && py >= y && py < y + h;
}

char *put_time(char *d, int minutes)
{
    int h = minutes / 60, m = minutes % 60;
    if (!cfg.clock24) h = (h + 11) % 12 + 1;
    if (cfg.clock24 || h >= 10) *d++ = (char)('0' + h / 10);
    *d++ = (char)('0' + h % 10);
    *d++ = ':';
    *d++ = (char)('0' + m / 10);
    *d++ = (char)('0' + m % 10);
    *d = 0;
    return d;
}

/* time and battery, ending at "right": atop the home screen, and in a window's title bar */
static void status(int right, int y, uint8_t ink)
{
    char t[8];
    int level = battery, x, i;
    bool charging = boot_BatteryCharging();

    put_time(t, sun_today().now);
    /* the battery as atmOS 1 drew it: four segments, in the theme's color while charging */
    x = right - 21;
    gfx_SetColor(ink);
    gfx_Rectangle(x, y, 19, 9);        /* a clear pixel all round the bars */
    gfx_FillRectangle(x + 19, y + 2, 2, 5);
    gfx_SetColor(charging ? PAL_SUN : level <= 1 ? PAL_BAD : PAL_GOOD);
    for (i = 0; i < level && i < 4; i++) gfx_FillRectangle(x + 2 + i * 4, y + 2, 3, 5);
    if (charging) {                             /* a bolt beside it, in the same color */
        static const uint8_t bolt[11][2] = { { 4, 3 }, { 3, 3 }, { 2, 3 }, { 1, 3 }, { 0, 7 },
            { 0, 7 }, { 3, 3 }, { 2, 3 }, { 1, 3 }, { 1, 2 }, { 0, 2 } };
        gfx_SetColor(PAL_SUN);
        x -= 11;
        for (i = 0; i < 11; i++) gfx_HorizLine(x + bolt[i][0], y - 1 + i, bolt[i][1]);
    }
    text_right(t, x - 7, y, ink);
}

static void date_line(void)
{
    static const char *const days[7] = { "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday",
                                         "Friday", "Saturday" };
    static const char *const months[12] = { "January", "February", "March", "April", "May",
        "June", "July", "August", "September", "October", "November", "December" };
    static const uint8_t shift[12] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 };
    uint8_t day, month;
    uint16_t year;
    char s[32], *d;
    int y;

    boot_GetDate(&day, &month, &year);
    if (month < 1 || month > 12) return;
    y = year - (month < 3);
    strcpy(s, days[(y + y / 4 - y / 100 + y / 400 + shift[month - 1] + day) % 7]);
    strcat(s, ", ");
    strcat(s, months[month - 1]);
    strcat(s, " ");
    d = s + strlen(s);
    if (day >= 10) *d++ = (char)('0' + day / 10);
    *d++ = (char)('0' + day % 10);
    *d = 0;
    text(s, MARGIN, 10, PAL_SKY);
}

/* ---------- the pointer ---------- */
static int shown_x = -1, shown_y;

static void erase_pointer(void)
{
    int x0 = shown_x - CURSOR_LEFT, y0 = shown_y - CURSOR_UP;
    int x1 = shown_x + CURSOR_RIGHT + 1, y1 = shown_y + CURSOR_DOWN + 1;
    if (shown_x < 0) return;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > 320) x1 = 320;
    if (y1 > 240) y1 = 240;
    gfx_BlitRectangle(gfx_buffer, (unsigned)x0, (uint8_t)y0, x1 - x0, y1 - y0);
    shown_x = -1;
}

static void draw_pointer(void)
{
    bool hand = hover >= 0 || docked >= 0 || (app && over(CLOSE_X - 2, 4, 22, 24));
    gfx_SetDrawScreen();
    art_cursor(hand ? CURSOR_HAND : CURSOR_ARROW, px, py);
    gfx_SetDrawBuffer();
    shown_x = px;
    shown_y = py;
}

static const char *app_name(int i)
{
    return i < BUILTINS ? builtin[i]->name : plugin_app_name(i - BUILTINS);
}

static void draw_dock(void)
{
    int i;

    if (dock_y >= DOCK_DOWN) return;
    rounded(DOCK_X, dock_y, DOCK_W, DOCK_H, PAL_CARD);
    for (i = 0; i < app_count; i++) {
        if (i == docked) rounded(ICON_X(i) - 3, dock_y + 1, ICON_W + 6, DOCK_H - 2, PAL_SUN);
        if (!art_icon(app_name(i), ICON_X(i), dock_y + 4)) {     /* a plugin: its initial */
            char initial[2] = { app_name(i)[0], 0 };
            rounded(ICON_X(i), dock_y + 4, ICON_W, ICON_W, PAL_SOFT);
            text(initial, ICON_X(i) + 12 - text_width(initial) / 2, dock_y + 12, PAL_CARD);
        }
        if (i == current) {
            gfx_SetColor(PAL_SUN);
            gfx_FillRectangle(ICON_X(i) + 9, dock_y + 29, 6, 2);
        }
    }
    if (docked >= 0) {
        int w = text_width(app_name(docked)) + 18;
        card(ICON_X(docked) + 12 - w / 2, dock_y - 22, w, 18);
        text(app_name(docked), ICON_X(docked) + 21 - w / 2, dock_y - 17, PAL_INK);
    }
}

static void draw_window(void);

/* the sky in rows y0 .. y1-1, but for what a window covers: less to draw, so screens come sooner */
static void backdrop(int y0, int y1)
{
    int y;

    if (!app) { sky_draw(y0, y1); return; }
    if (y0 < 34) sky_draw(y0, 34);                      /* the window's rounded ends */
    for (y = y0 < 34 ? 34 : y0; y < y1 && y < 228; y++) sky_sides(y, 6);
    if (y1 > 228) sky_draw(y0 > 228 ? y0 : 228, y1);
}

/* copies to the screen only the rows of y0 .. y1-1 that differ from what is on it. A row with the
 * pointer on it differs, so that goes too. */
static void show(int y0, int y1)
{
    uint8_t *screen, *from, *to;
    int y;

    gfx_SetDrawScreen();
    screen = &gfx_vbuffer[0][0];
    gfx_SetDrawBuffer();
    gfx_Wait();
    from = &gfx_vbuffer[y0][0];
    to = screen + y0 * 320;
    for (y = y0; y < y1; y++, from += 320, to += 320)
        if (memcmp(to, from, 320)) memcpy(to, from, 320);
}

/* the dock and whatever is around it, alone */
static void paint_band(void)
{
    erase_pointer();
    backdrop(BAND_Y, 240);
    if (app) draw_window();
    draw_dock();
    show(BAND_Y, 240);
}

/* In an app it comes up when the pointer touches the bottom edge below it, and goes as soon as
 * the pointer is no longer on it */
static void slide_dock(void)
{
    bool across = px >= DOCK_X && px < DOCK_X + DOCK_W;
    int target = dock_y;
    if (!app) return;
    if (across && py >= 226) target = DOCK_UP;
    else if (!across || py < DOCK_UP) target = DOCK_DOWN;
    if (target == dock_y) return;
    dock_y += target < dock_y ? -12 : 12;
    paint_band();
}

/* a window: a title bar with the clock, battery and close button, over a body the app draws in */
static void draw_window(void)
{
    card(6, 28, 308, 206);
    gfx_SetColor(PAL_CARD);
    gfx_FillRectangle(6, 28, 308, 6);                   /* square where it meets the title bar */
    app->draw();
}

/* the rows above the body: the date, or the window's title bar */
static void draw_top(void)
{
    sky_draw(0, TOP_H);
    if (!app) {
        status(320 - MARGIN, 10, PAL_SKY);
        date_line();
        return;
    }
    card(6, 4, 308, 24);
    gfx_SetColor(PAL_CARD);
    gfx_FillRectangle(6, 18, 308, 10);
    gfx_SetColor(PAL_SOFT);
    gfx_FillRectangle(6, 27, 308, 1);
    text(app->name, MARGIN, 11, PAL_INK);
    status(CLOSE_X - 8, 11, PAL_INK);
    rounded(CLOSE_X, 7, 17, 17, PAL_BAD);
    gfx_SetColor(PAL_CARD);
    gfx_Line(CLOSE_X + 5, 12, CLOSE_X + 11, 18);
    gfx_Line(CLOSE_X + 5, 18, CLOSE_X + 11, 12);
}

/* the whole screen: only when it changes to another one */
static void draw(void)
{
    draw_top();
    backdrop(TOP_H, 240);
    if (app) draw_window();
    draw_dock();
    show(0, 240);
    shown_x = -1;
}

/* ---------- keys ---------- */
bool hit(int group, uint8_t bit)
{
    return (keys[group] & bit) && !(was[group] & bit);
}

int digit_hit(void)
{
    static const uint8_t where[10][2] = { { 3, 0 }, { 3, 1 }, { 4, 1 }, { 5, 1 }, { 3, 2 },
        { 4, 2 }, { 5, 2 }, { 3, 3 }, { 4, 3 }, { 5, 3 } };
    int i;
    for (i = 0; i < 10; i++)
        if (hit(where[i][0], (uint8_t)(1u << where[i][1]))) return i;
    return -1;
}

static void scan(void)
{
    int i;
    kb_Scan();
    for (i = 0; i < 8; i++) { was[i] = keys[i]; keys[i] = (uint8_t)kb_Data[i]; }
}

static void move_pointer(void)
{
    static uint8_t held;
    int dx = 0, dy = 0, step;

    if (keys[7] & kb_Left) dx--;
    if (keys[7] & kb_Right) dx++;
    if (keys[7] & kb_Up) dy--;
    if (keys[7] & kb_Down) dy++;
    if (!dx && !dy) { held = 0; return; }
    if (held < 60) held++;
    step = 1 + held / 3;                        /* precise on a tap, quick when held */
    if (step > 7) step = 7;
    px += dx * step;
    py += dy * step;
    if (px < 0) px = 0;
    if (px > 319) px = 319;
    if (py < 0) py = 0;
    if (py > 228) py = 228;
}

/* ---------- settings ---------- */
static void save_settings(void)
{
    uint8_t h = ti_Open(SETTINGS_VAR, "w");
    if (!h) return;
    ti_Write(&cfg, sizeof cfg, 1, h);
    ti_Close(h);
}

static void load_settings(void)
{
    settings_t s = cfg;
    uint8_t h = ti_Open(SETTINGS_VAR, "r");
    if (!h) return;
    /* one saved before there were fonts is a byte shorter */
    if (ti_Read(&s, 1, sizeof s, h) >= 3 && s.look <= LOOK_DARK + theme_count() &&
        s.clock24 < 2 && s.stock < 2 && s.font <= font_count()) cfg = s;
    ti_Close(h);
}

/* ---------- running other programs ---------- */
static uint8_t runner_preferences[20];

/* gfx_End shows the OS's 16 bit screen while the memory still holds ours: blank it first */
static void end_graphics(void)
{
    memset(gfx_vram, 0, GFX_LCD_WIDTH * GFX_LCD_HEIGHT * 2);
    gfx_End();
}

/* src/flash_apps.s */
void *flash_apps_find_app(const char *name);
void flash_apps_launch(void *header);

void run_app(const char *name)
{
    void *header = flash_apps_find_app(name);
    if (!header) return;
    save_settings();
    end_graphics();
    flash_apps_launch(header);
}

/* does not come back: when the program ends, atmOS starts afresh */
void run_program(const char *name, uint8_t type)
{
    static char program[9];
    uint8_t head[5], h, kind = PROGRAM_BASIC;

    strncpy(program, name, 8);
    h = ti_OpenVar(program, "r", type);
    if (h) {
        kind = program_kind_from_signature(head, ti_Read(head, 1, sizeof head, h));
        ti_Close(h);
    }
    save_settings();
    end_graphics();
    asm_runProgram_run(program, type, kind, runner_preferences);
}

/* ---------- the loop ---------- */
static void go_home(void)
{
    app = NULL;
    current = hover = docked = -1;
    dock_y = DOCK_UP;
}

static void open_app(int i)
{
    app = i < BUILTINS ? builtin[i] : plugin_app_load(i - BUILTINS);
    if (!app) { go_home(); return; }        /* no room for it */
    current = i;
    hover = docked = -1;
    /* opened from the dock, the pointer is still on it: it stays until the pointer leaves */
    dock_y = px >= DOCK_X && px < DOCK_X + DOCK_W && py >= DOCK_UP ? DOCK_UP : DOCK_DOWN;
    if (app->open) app->open();
}

static int dock_under_pointer(void)
{
    int i;
    if (dock_y == DOCK_UP)
        for (i = 0; i < app_count; i++)
            if (over(ICON_X(i) - 6, DOCK_UP, 36, 240 - DOCK_UP)) return i;
    return -1;
}

static int under_pointer(void)
{
    /* the dock lies over an app, so nothing below it is pointed at */
    if (!app || !app->hot || (dock_y < DOCK_DOWN && py >= dock_y)) return -1;
    return app->hot();
}

enum { SAME, WINDOW, SCREEN };          /* how much has to be painted again */

static int step(void)
{
    bool click = hit(6, kb_Enter) || hit(1, kb_2nd);
    int n, redraw = SAME;

    move_pointer();
    if (app) {
        bool covered = dock_y < DOCK_DOWN && py >= dock_y;
        /* (Enter in an app that types, as Notes does, is typing, so there it clicks only the dock and "back") */
        if (hit(6, kb_Clear)) {
            if (app->back && app->back()) {
                hover = under_pointer();        /* of the page now showing */
                return WINDOW;
            }
            go_home();
            redraw = SCREEN;
        } else if (click && over(CLOSE_X - 2, 4, 22, 24)) {
            go_home();
            redraw = SCREEN;
        } else if (click && docked >= 0 && !(docked == current && app->typing)) {
            open_app(docked);
            redraw = SCREEN;
        } else {
            settings_t before = cfg;
            if (app->input(click && !app->typing && !covered)) redraw = WINDOW;
            /* a setting shows outside the window too */
            if (memcmp(&before, &cfg, sizeof cfg)) redraw = SCREEN;
        }
    } else {
        if (hit(6, kb_Clear)) { running = false; return SAME; }
        if (click && docked >= 0) { open_app(docked); redraw = SCREEN; }
        n = digit_hit();
        if (n >= 1 && n <= app_count) { open_app(n - 1); redraw = SCREEN; }
    }

    n = dock_under_pointer();
    if (n != docked) {
        docked = n;
        if (redraw == SAME) paint_band();
    }
    n = under_pointer();
    if (n != hover) {
        int old = hover;
        hover = n;
        if (redraw == SAME && app && app->item) {   /* repaint only what the highlight left */
            erase_pointer();
            if (old >= 0) app->item(old, false);
            if (n >= 0) app->item(n, true);
        }
    }
    return redraw;
}

static void shell(void)
{
    int minute = -1, charging = -1, frames = 50, i;      /* 50: paint at once */

    gfx_Begin();
    gfx_SetDrawBuffer();
    fontlib_SetWindowFullScreen();
    fontlib_SetTransparency(true);
    fontlib_SetNewlineOptions(0);
    plugins_scan();
    app_count = BUILTINS + plugin_app_count();
    load_settings();
    ui_font(cfg.font);
    menus_setting();
    sky_colors();
    sky_setup();
    scan();
    for (i = 0; i < 8; i++) was[i] = keys[i];
    gfx_SetTransparentColor(255);
    hover = -1;
    running = true;

    while (running) {
        int redraw;
        bool tick = false;

        scan();
        redraw = step();
        if (++frames >= 50) {                   /* the clock and the battery */
            int now = sun_today().now, c = boot_BatteryCharging();
            frames = 0;
            if (now != minute || c != charging) {
                if (minute < 0) redraw = SCREEN;       /* the first paint */
                battery = boot_GetBatteryStatus();
                minute = now;
                charging = c;
                sky_colors();                   /* the hour may have turned */
                tick = true;
            }
        }
        if (!running) break;
        if (redraw != SCREEN) slide_dock();
        if (redraw == SCREEN) {
            draw();
        } else if (redraw == WINDOW) {
            erase_pointer();
            draw_window();
            draw_dock();
            show(TOP_H, 240);
            shown_x = -1;
        }
        if (tick && redraw != SCREEN) {
            erase_pointer();
            draw_top();
            show(0, TOP_H);
            shown_x = -1;
        }
        if (px != shown_x || py != shown_y) {
            erase_pointer();
            draw_pointer();
        }
        delay(10);
    }
    save_settings();
    end_graphics();
}

/* A Flash App finds its libraries already loaded, or must say which is missing */
static bool libraries_ready(void)
{
    const char *missing = !libload_IsLibLoaded(FILEIOC) ? "FILEIOC"
                        : !libload_IsLibLoaded(FONTLIBC) ? "FONTLIBC"
                        : !libload_IsLibLoaded(GRAPHX) ? "GRAPHX"
                        : !libload_IsLibLoaded(KEYPADC) ? "KEYPADC" : NULL;
    if (!missing) return true;
    os_ClrHome();
    os_PutStrFull("Missing CE library:");
    os_NewLine();
    os_PutStrFull(missing);
    os_NewLine();
    os_PutStrFull("Send clibs.8xg");
    while (os_GetCSC()) {}
    while (!os_GetCSC()) {}
    return false;
}

void menus_setting(void)
{
    /* the hooks read this while atmOS is closed (src/asm/include/hook_vars.inc) */
    *(volatile uint8_t *)(0xE30800 + 53) = cfg.stock ? 0xA5 : 0;
}

static void start(void)
{
    asm_oslaunch_install();
    asm_osSizeMenu_install();
    shell();
}

/* Keeping a variable safe from a RAM reset means writing flash: only done on the OS stack */
static void archive(const char *name)
{
    uint8_t h = ti_Open(name, "r");
    if (!h) return;
    if (!ti_IsArchived(h)) ti_SetArchiveStatus(true, h);
    ti_Close(h);
}

/* ...and while atmOS runs they are in RAM, so that saving them never touches flash: a flash write
 * from atmOS's own stack resets the calculator. Also only on the OS stack. */
static void unarchive(const char *name)
{
    uint8_t h = ti_Open(name, "r");
    if (!h) return;
    if (ti_IsArchived(h)) ti_SetArchiveStatus(false, h);
    ti_Close(h);
}

#define STACK_SIZE 8192

int main(void)
{
    uint8_t *stack;

    if (!libraries_ready()) return 0;
    unarchive(SETTINGS_VAR);
    unarchive("ATM2NOTE");
    /* The OS launches an app a few calls deep, with little stack left before the address whose
     * writing resets the calculator: atmOS runs on a stack of its own, from the heap. */
    stack = malloc(STACK_SIZE);
    if (stack && (uintptr_t)stack < 0xD1A881u && (uintptr_t)stack + STACK_SIZE > 0xD1787Cu)
        stack = NULL;
    if (stack) shell_call_on_stack(start, stack + STACK_SIZE);
    else start();
    archive(SETTINGS_VAR);
    archive("ATM2NOTE");
    return 0;
}
