/* Files: the programs, AppVars and Apps, a tab for each (click it, or press y=, window or zoom),
 * a row for each item. Click one, or press its number: programs and Apps run, an AppVar shows what
 * is in it. A letter jumps to the names starting with it. */
#include <stdlib.h>
#include <fileioc.h>
#include <graphx.h>
#include <keypadc.h>
#include <string.h>
#include "../atmos.h"
#include "../program_kind.h"
#include "../file_icons.inc"

#define MAX_FILES 120
#define PER_PAGE  6
#define ROW_Y(i)  (54 + (i) * 24)
#define TAB_X(i)  (12 + (i) * 100)
#define TAB_Y     32
#define PREV      PER_PAGE              /* what under() answers, past the rows */
#define NEXT      (PER_PAGE + 1)
#define TAB0      (PER_PAGE + 2)
#define ROW_X     12
#define ROW_W     296
#define FOOT_Y    206

static struct { char name[9]; uint8_t type, kind; unsigned size; } *files;       /* heap */
static int count, at, tab;
static int viewing = -1;                /* the AppVar being looked into */
enum { PROGRAMS, APPVARS, APPS };

/* src/flash_apps.s */
bool app_next(char *name);              /* the App after "name" (empty: the first) */
void *flash_apps_find_app(const char *name);
void flash_apps_launch(void *header);

/* keeps the list in order as it is filled */
static int insert(const char *name)
{
    int i;
    for (i = count; i > 0 && strcmp(files[i - 1].name, name) > 0; i--) files[i] = files[i - 1];
    strncpy(files[i].name, name, 8);
    files[i].name[8] = 0;
    count++;
    return i;
}

static void list(void)
{
    void *vat = NULL;
    uint8_t type, head[5], h;
    char *name, app[9] = { 0 };
    int i;

    count = at = 0;
    viewing = -1;
    if (tab == APPS) {
        while (count < MAX_FILES && app_next(app))
            if (strcmp(app, "atmOS")) files[insert(app)].type = 0;
    } else {
        while (count < MAX_FILES && (name = ti_DetectAny(&vat, NULL, &type)) != NULL) {
            if (tab == APPVARS ? type != OS_TYPE_APPVAR
                               : type != OS_TYPE_PRGM && type != OS_TYPE_PROT_PRGM) continue;
            if ((uint8_t)name[0] < 'A' || !strcmp(name, "ATMOS")) continue; /* hidden, or ours */
            i = insert(name);
            files[i].type = type;
        }
    }
    for (i = 0; i < count; i++) {
        files[i].kind = PROGRAM_BASIC;
        files[i].size = 0;
        if (tab == APPS || !(h = ti_OpenVar(files[i].name, "r", files[i].type))) continue;
        if (tab == PROGRAMS)
            files[i].kind = program_kind_from_signature(head, ti_Read(head, 1, sizeof head, h));
        files[i].size = ti_GetSize(h) + strlen(files[i].name) + 9;      /* as the OS counts it */
        ti_Close(h);
    }
}

static void open(void)
{
    if (!files) files = malloc(MAX_FILES * sizeof *files);
    tab = PROGRAMS;
    list();
}

/* a 16 x 16 icon in the OS's colors */
static void picture(const uint8_t *p, int x, int y)
{
    int down, across;
    for (down = 0; down < 16; down++)
        for (across = 0; across < 16; across++) {
            gfx_SetColor(ti_cube[*p++]);
            gfx_SetPixel(x + across, y + down);
        }
}

/* an App's own icon, if it has one */
static bool app_icon(const char *name, int x, int y)
{
    const uint8_t *code = flash_apps_find_app(name), *p;

    if (!code) return false;
    code += 0x100;
    p = code + (*(const unsigned *)(code + 0x12));
    if (!*p) p += 5;                    /* CEdev's: a jump past the icon comes first */
    if (p[0] != 1 || p[1] != 16 || p[2] != 16) return false;
    picture(p + 3, x, y);
    return true;
}

/* the program's own 16 x 16 icon (01 10 10 and 256 color bytes, near the start), else one for
 * its kind */
static void icon(int f, int x, int y)
{
    static const uint8_t art_of[5] = { 0, 1, 2, 3, 0 };        /* by program kind */
    uint8_t h;

    if (tab == APPS && app_icon(files[f].name, x, y)) return;
    if (tab == PROGRAMS && (h = ti_OpenVar(files[f].name, "r", files[f].type))) {
        unsigned size = ti_GetSize(h), i;
        const uint8_t *data = ti_GetDataPtr(h);
        ti_Close(h);
        for (i = 0; i < 32 && i + 3 + 256 <= size; i++)
            if (data[i] == 1 && data[i + 1] == 16 && data[i + 2] == 16) {
                picture(data + i + 3, x, y);
                return;
            }
    }
    gfx_TransparentSprite((const gfx_sprite_t *)kind_art[art_of[files[f].kind]], x, y);
}

/* "277B" or "31.5KB" */
static void size_text(char *d, unsigned size)
{
    char t[10];
    int n = 0, tenth = -1;
    unsigned v = size;

    if (size >= 1000) {
        tenth = (int)((size % 1024) * 10 / 1024);
        v = size / 1024;
    }
    do { t[n++] = (char)('0' + v % 10); v /= 10; } while (v);
    while (n) *d++ = t[--n];
    if (tenth >= 0) {
        *d++ = '.';
        *d++ = (char)('0' + tenth);
        *d++ = 'K';
    }
    *d++ = 'B';
    *d = 0;
}

static int pages(void)
{
    return count ? (count + PER_PAGE - 1) / PER_PAGE : 1;
}

/* where a row (0 .. PER_PAGE-1), "Previous", "Next" or a tab is */
static void place(int i, int *x, int *y, int *w, int *h)
{
    if (i >= TAB0) {
        *x = TAB_X(i - TAB0); *y = TAB_Y; *w = 96; *h = 18;
        return;
    }
    *x = i <= PREV ? ROW_X : 320 - ROW_X - 80;
    *y = i < PER_PAGE ? ROW_Y(i) : FOOT_Y;
    *w = i < PER_PAGE ? ROW_W : 80;
    *h = 22;
}

static void paint(int i, bool on)
{
    static const char *const tabs[3] = { "Programs", "AppVars", "Apps" };
    int f = at / PER_PAGE * PER_PAGE + i, x, y, w, h;
    uint8_t ink;
    char s[12];

    if (i < PER_PAGE && f >= count) return;
    place(i, &x, &y, &w, &h);
    gfx_SetColor(PAL_CARD);
    gfx_FillRectangle(x, y, w, h);
    if (i >= TAB0) {
        ink = row(y, x, w, h, on || i - TAB0 == tab);
        text(tabs[i - TAB0], x + (w - text_width(tabs[i - TAB0])) / 2, y + 5, ink);
        return;
    }
    ink = row(y, x, w, h, on);              /* only the highlighted one stands out */
    if (i >= PER_PAGE) {
        const char *label = i == PREV ? "Previous" : "Next";
        text(label, x + (w - text_width(label)) / 2, y + 7, ink);
        return;
    }
    s[0] = (char)('1' + i);
    s[1] = 0;
    text(s, x + 10, y + 7, on ? ink : PAL_SOFT);
    icon(f, x + 26, y + 3);
    text(files[f].name, x + 52, y + 7, ink);
    if (tab == APPS) return;
    size_text(s, files[f].size);
    text_right(s, x + w - 12, y + 7, on ? ink : PAL_SOFT);
}

static int under(void)
{
    int i, x, y, w, h;
    if (viewing >= 0) return -1;
    for (i = 0; i < TAB0 + 3; i++) {
        if (i < PER_PAGE && at / PER_PAGE * PER_PAGE + i >= count) continue;
        if ((i == PREV || i == NEXT) && pages() < 2) continue;
        place(i, &x, &y, &w, &h);
        if (over(x, y, w, h + 2)) return i;
    }
    return -1;
}

static void item(int i, bool on)
{
    int x, y, w, h;
    if (viewing >= 0) return;
    place(i, &x, &y, &w, &h);
    paint(i, on);
    gfx_BlitRectangle(gfx_buffer, x, y, w, h);
}

/* an AppVar: its size, where it is, and its first bytes as text */
static void look(void)
{
    uint8_t h = ti_Open(files[viewing].name, "r");
    char s[24];
    unsigned size, i, n;
    const uint8_t *data;

    text(files[viewing].name, MARGIN, 38, PAL_INK);
    if (!h) return;
    size = ti_GetSize(h);
    data = ti_GetDataPtr(h);
    size_text(s, size);
    text_right(s, 320 - MARGIN, 38, PAL_SOFT);
    text(ti_IsArchived(h) ? "In the archive" : "In RAM", MARGIN, 56, PAL_SOFT);
    ti_Close(h);
    for (i = 0; i < 7 && i * 20 < size; i++) {
        for (n = 0; n < 20 && i * 20 + n < size; n++) {
            uint8_t c = data[i * 20 + n];
            s[n] = c >= ' ' && c < 127 ? (char)c : '.';
        }
        s[n] = 0;
        text(s, MARGIN, 82 + (int)i * 18, PAL_INK);
    }
    text("Clear goes back", MARGIN, 216, PAL_SOFT);
}

static void draw(void)
{
    static const char *const none[3] = { "No programs yet.", "No AppVars yet.", "No other Apps." };
    int i, hot = under();

    if (viewing >= 0) { look(); return; }
    for (i = TAB0; i < TAB0 + 3; i++) paint(i, i == hot);
    if (!count) {
        text(none[tab], 160 - text_width(none[tab]) / 2, 126, PAL_SOFT);  /* mid-window */
        return;
    }
    for (i = 0; i < PER_PAGE; i++) paint(i, i == hot);
    if (pages() > 1) {
        paint(PREV, hot == PREV);
        paint(NEXT, hot == NEXT);
    }
}

static bool back(void)
{
    if (viewing < 0) return false;
    viewing = -1;
    return true;
}

static void run(int f)
{
    if (tab == APPVARS) viewing = f;
    else if (tab == APPS) run_app(files[f].name);
    else run_program(files[f].name, files[f].type);
}

static bool input(bool click)
{
    static const char *const letters[5] = { "XSNIDA", " YTOJEB", " ZUPKFC", "  VQLG", "  WRMH" };
    static const uint8_t tab_key[3] = { kb_Yequ, kb_Window, kb_Zoom };
    int g, b, i, hot = under(), page = at / PER_PAGE, n;

    if (viewing >= 0) return false;
    for (i = 0; i < 3; i++)
        if (hit(1, tab_key[i]) || (click && hot == TAB0 + i)) {
            tab = i;
            list();
            return true;
        }
    if (!count) return false;
    n = digit_hit();
    if (n >= 1 && n <= PER_PAGE && page * PER_PAGE + n - 1 < count) {
        run(page * PER_PAGE + n - 1);
        return true;
    }
    if (click && hot >= 0) {
        if (hot < PER_PAGE) run(page * PER_PAGE + hot);
        else at = (page + (hot == PREV ? pages() - 1 : 1)) % pages() * PER_PAGE;
        return true;
    }
    for (g = 0; g < 5; g++)
        for (b = 0; letters[g][b]; b++)
            if (letters[g][b] != ' ' && hit(2 + g, (uint8_t)(1u << (b + (g == 0 ? 1 : 0)))))
                for (i = 0; i < count; i++)
                    if (files[i].name[0] == letters[g][b]) { at = i; return true; }
    return false;
}

const app_t files_app = { "Files", open, draw, input, back, false, under, item };
