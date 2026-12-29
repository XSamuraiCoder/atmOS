/* Files: the programs, in alphabetical order. Arrows choose, Enter runs; left and right turn the
 * page; a letter key jumps to the programs starting with it. */
#include <fileioc.h>
#include <graphx.h>
#include <keypadc.h>
#include <string.h>
#include "../atmos.h"
#include "../program_kind.h"

#define MAX_FILES 120
#define PER_PAGE  7

static struct { char name[9]; uint8_t type, kind; } files[MAX_FILES];
static const char *const kinds[] = { "Assembly", "C", "BASIC", "ICE", "Assembly" };
static int count, at;

static uint8_t kind_of(const char *name, uint8_t type)
{
    uint8_t head[5], h = ti_OpenVar(name, "r", type), kind = PROGRAM_BASIC;
    if (!h) return kind;
    kind = program_kind_from_signature(head, ti_Read(head, 1, sizeof head, h));
    ti_Close(h);
    return kind;
}

static void open(void)
{
    void *vat = NULL;
    uint8_t type;
    char *name;
    int i;

    count = at = 0;
    while (count < MAX_FILES && (name = ti_DetectAny(&vat, NULL, &type)) != NULL) {
        if (type != OS_TYPE_PRGM && type != OS_TYPE_PROT_PRGM) continue;
        if ((uint8_t)name[0] < 'A' || !strcmp(name, "ATMOS")) continue;    /* hidden, or us */
        for (i = count; i > 0 && strcmp(files[i - 1].name, name) > 0; i--) files[i] = files[i - 1];
        strncpy(files[i].name, name, 8);
        files[i].name[8] = 0;
        files[i].type = type;
        count++;
    }
    for (i = 0; i < count; i++) files[i].kind = kind_of(files[i].name, files[i].type);
}

static int pages(void)
{
    return count ? (count + PER_PAGE - 1) / PER_PAGE : 1;
}

#define ROW_Y(i) (34 + (i) * ROW_H)
#define FOOT_Y   208

static int under(void)
{
    int i, first = at / PER_PAGE * PER_PAGE;
    for (i = 0; first + i < count && i < PER_PAGE; i++)
        if (over(MARGIN - 6, ROW_Y(i), LINE_W + 12, ROW_H)) return i;
    if (pages() > 1 && over(MARGIN, FOOT_Y, 80, 22)) return PER_PAGE;
    if (pages() > 1 && over(320 - MARGIN - 80, FOOT_Y, 80, 22)) return PER_PAGE + 1;
    return -1;
}

/* one row (0 .. PER_PAGE-1), or "Previous" (PER_PAGE) / "Next" (PER_PAGE+1) */
static void paint(int i, bool on)
{
    int first = at / PER_PAGE * PER_PAGE;

    if (i >= PER_PAGE) {
        uint8_t color = on ? PAL_SUN : PAL_INK;
        if (i == PER_PAGE) text("Previous", MARGIN, FOOT_Y + 8, color);
        else text_right("Next", 320 - MARGIN, FOOT_Y + 8, color);
    } else if (first + i < count) {
        uint8_t ink;
        gfx_SetColor(PAL_CARD);
        gfx_FillRectangle(MARGIN - 6, ROW_Y(i), LINE_W + 12, ROW_H - 2);
        ink = row(ROW_Y(i), on);
        text(files[first + i].name, MARGIN, ROW_Y(i) + 7, ink);
        text_right(kinds[files[first + i].kind], 320 - MARGIN, ROW_Y(i) + 7, on ? ink : PAL_SOFT);
    }
}

static void item(int i, bool on)
{
    paint(i, on);
    gfx_BlitRectangle(gfx_buffer, MARGIN - 6, i >= PER_PAGE ? FOOT_Y : ROW_Y(i), LINE_W + 12,
                      ROW_H - 2);
}

static void draw(void)
{
    int i, hot = under();

    if (!count) {
        text("No programs yet. Send one to the calculator.", MARGIN, 44, PAL_INK);
        return;
    }
    for (i = 0; i < PER_PAGE; i++) paint(i, i == hot);
    if (pages() > 1) {
        paint(PER_PAGE, hot == PER_PAGE);
        paint(PER_PAGE + 1, hot == PER_PAGE + 1);
    }
}

static bool input(bool click)
{
    static const char *const letters[5] = { "XSNIDA", " YTOJEB", " ZUPKFC", "  VQLG", "  WRMH" };
    int g, b, i, hot = under();

    if (!count) return false;
    if (click && hot >= 0) {
        int page = at / PER_PAGE;
        if (hot < PER_PAGE) {
            at = page * PER_PAGE + hot;
            run_program(files[at].name, files[at].type);
        } else {
            at = (page + (hot == PER_PAGE ? pages() - 1 : 1)) % pages() * PER_PAGE;
        }
        return true;
    }
    for (g = 0; g < 5; g++)
        for (b = 0; letters[g][b]; b++)
            if (letters[g][b] != ' ' &&
                hit(2 + g, (uint8_t)(1u << (b + (g == 0 ? 1 : 0)))))
                for (i = 0; i < count; i++)
                    if (files[i].name[0] == letters[g][b]) { at = i; return true; }
    return false;
}

const app_t files_app = { "Files", open, draw, input, 0, false, under, item };
