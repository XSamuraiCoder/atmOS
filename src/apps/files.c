/* Files: the programs, a card for each, as in the TI-OS menus. Click one, or press its number,
 * to run it; a letter jumps to the programs starting with it. */
#include <fileioc.h>
#include <graphx.h>
#include <keypadc.h>
#include <string.h>
#include "../atmos.h"
#include "../program_kind.h"
#include "../file_icons.inc"

#define MAX_FILES 120
#define PER_PAGE  7
#define ROW_Y(i)  (32 + (i) * 24)
#define ROW_X     8
#define ROW_W     304
#define FOOT_Y    206

static struct { char name[9]; uint8_t type, kind; unsigned size; } files[MAX_FILES];
static int count, at;

static void open(void)
{
    void *vat = NULL;
    uint8_t type, head[5], h;
    char *name;
    int i;

    count = at = 0;
    while (count < MAX_FILES && (name = ti_DetectAny(&vat, NULL, &type)) != NULL) {
        if (type != OS_TYPE_PRGM && type != OS_TYPE_PROT_PRGM) continue;
        if ((uint8_t)name[0] < 'A' || !strcmp(name, "ATMOS")) continue;     /* hidden, or ours */
        for (i = count; i > 0 && strcmp(files[i - 1].name, name) > 0; i--) files[i] = files[i - 1];
        strncpy(files[i].name, name, 8);
        files[i].name[8] = 0;
        files[i].type = type;
        count++;
    }
    for (i = 0; i < count; i++) {
        files[i].kind = PROGRAM_BASIC;
        files[i].size = 0;
        h = ti_OpenVar(files[i].name, "r", files[i].type);
        if (!h) continue;
        files[i].kind = program_kind_from_signature(head, ti_Read(head, 1, sizeof head, h));
        files[i].size = ti_GetSize(h) + strlen(files[i].name) + 9;      /* as the OS counts it */
        ti_Close(h);
    }
}

/* the program's own 16 x 16 icon (01 10 10 and 256 color bytes, near the start), else one for
 * its kind */
static void icon(int f, int x, int y)
{
    static const uint8_t art_of[5] = { 0, 1, 2, 3, 0 };        /* by program kind */
    uint8_t h = ti_OpenVar(files[f].name, "r", files[f].type);

    if (h) {
        unsigned size = ti_GetSize(h), i;
        const uint8_t *data = ti_GetDataPtr(h);
        ti_Close(h);
        for (i = 0; i < 32 && i + 3 + 256 <= size; i++)
            if (data[i] == 1 && data[i + 1] == 16 && data[i + 2] == 16) {
                const uint8_t *p = data + i + 3;
                int down, across;
                for (down = 0; down < 16; down++)
                    for (across = 0; across < 16; across++) {
                        gfx_SetColor(ti_cube[*p++]);
                        gfx_SetPixel(x + across, y + down);
                    }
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

/* where a card (0 .. PER_PAGE-1), "Previous" (PER_PAGE) or "Next" (PER_PAGE+1) is */
static void place(int i, int *x, int *y, int *w, int *h)
{
    *x = i <= PER_PAGE ? ROW_X : 320 - ROW_X - 80;
    *y = i < PER_PAGE ? ROW_Y(i) : FOOT_Y;
    *w = i < PER_PAGE ? ROW_W : 80;
    *h = 22;
}

static void paint(int i, bool on)
{
    int f = at / PER_PAGE * PER_PAGE + i, x, y, w, h;
    uint8_t ink = on ? PAL_ON_SUN : PAL_INK;
    char s[12];

    if (i < PER_PAGE && f >= count) return;
    place(i, &x, &y, &w, &h);
    card(x, y, w, h);
    if (on) {
        gfx_SetColor(PAL_SUN);
        gfx_FillRectangle(x + 2, y, w - 4, h);
        gfx_FillRectangle(x, y + 2, w, h - 4);
    }
    if (i >= PER_PAGE) {
        const char *label = i == PER_PAGE ? "Previous" : "Next";
        text(label, x + (w - text_width(label)) / 2, y + 7, ink);
        return;
    }
    s[0] = (char)('1' + i);
    s[1] = 0;
    text(s, x + 10, y + 7, on ? ink : PAL_SOFT);
    icon(f, x + 26, y + 3);
    text(files[f].name, x + 52, y + 7, ink);
    size_text(s, files[f].size);
    text_right(s, x + w - 12, y + 7, on ? ink : PAL_SOFT);
}

static int under(void)
{
    int i, x, y, w, h;
    for (i = 0; i < PER_PAGE + 2; i++) {
        if (i < PER_PAGE && at / PER_PAGE * PER_PAGE + i >= count) continue;
        if (i >= PER_PAGE && pages() < 2) continue;
        place(i, &x, &y, &w, &h);
        if (over(x, y, w, h + 2)) return i;
    }
    return -1;
}

static void item(int i, bool on)
{
    int x, y, w, h;
    place(i, &x, &y, &w, &h);
    sky_draw(y, y + h);                     /* what shows at the rounded corners */
    if (i >= PER_PAGE) {                    /* the other button shares these rows */
        paint(PER_PAGE, i == PER_PAGE && on);
        paint(PER_PAGE + 1, i == PER_PAGE + 1 && on);
        gfx_BlitRectangle(gfx_buffer, 0, y, 320, h);
    } else {
        paint(i, on);
        gfx_BlitRectangle(gfx_buffer, x, y, w, h);
    }
}

static void draw(void)
{
    int i, hot = under();

    if (!count) {
        card(ROW_X, 32, ROW_W, 40);
        text("No programs yet. Send one to the calculator.", ROW_X + 12, 48, PAL_INK);
        return;
    }
    for (i = 0; i < PER_PAGE; i++) paint(i, i == hot);
    if (pages() > 1) {
        paint(PER_PAGE, hot == PER_PAGE);
        paint(PER_PAGE + 1, hot == PER_PAGE + 1);
    }
}

static void run(int f)
{
    run_program(files[f].name, files[f].type);
}

static bool input(bool click)
{
    static const char *const letters[5] = { "XSNIDA", " YTOJEB", " ZUPKFC", "  VQLG", "  WRMH" };
    int g, b, i, hot = under(), page = at / PER_PAGE, n;

    if (!count) return false;
    n = digit_hit();
    if (n >= 1 && n <= PER_PAGE && page * PER_PAGE + n - 1 < count) run(page * PER_PAGE + n - 1);
    if (click && hot >= 0) {
        if (hot < PER_PAGE) run(page * PER_PAGE + hot);
        else at = (page + (hot == PER_PAGE ? pages() - 1 : 1)) % pages() * PER_PAGE;
        return true;
    }
    for (g = 0; g < 5; g++)
        for (b = 0; letters[g][b]; b++)
            if (letters[g][b] != ' ' && hit(2 + g, (uint8_t)(1u << (b + (g == 0 ? 1 : 0)))))
                for (i = 0; i < count; i++)
                    if (files[i].name[0] == letters[g][b]) { at = i; return true; }
    return false;
}

const app_t files_app = { "Files", open, draw, input, 0, false, under, item };
