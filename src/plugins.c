/* plugins.c - finds the plugins, and loads app plugins. Hooks are run by asm/plugins.s. */
#include <fileioc.h>
#include <fontlibc.h>
#include <graphx.h>
#include <stdlib.h>
#include <string.h>
#include <ti/vars.h>
#include "plugins.h"

#define MAX_EACH 4                      /* of each kind */
#define MAX_FONTS 6                     /* and font packs */
#define FONT_MAX 8192                   /* one font out of a pack */
#define FONT_TALL 18                    /* and no taller, to fit the rows */
/* where asm/plugins.s looks for the hooks' variable names (asm/include/hook_vars.inc) */
#define HOOK_NAMES ((char *)(0xE30800 + 112))

typedef struct { char var[9], name[9]; } plugin_t;
enum { THEME, APP, HOOK, MENU, KINDS };
static plugin_t found[KINDS][MAX_EACH];
static uint8_t count[KINDS];
static struct { char name[9]; unsigned at; } fonts[MAX_FONTS];     /* at: where in the pack */
static uint8_t fonts_n;

/* a fontlibc font pack's tallest font that fits, the first of them: where it is, or 0 */
static unsigned best_font(const uint8_t *data)
{
    const fontlib_font_pack_t *pack = (const fontlib_font_pack_t *)data;
    unsigned best = 0;
    uint8_t i, tall = 0;

    for (i = 0; i < pack->fontCount; i++) {
        unsigned at = (unsigned)pack->font_list[i];
        const fontlib_font_t *f = (const fontlib_font_t *)(data + at);
        if (!f->fontVersion && f->height > tall && f->height <= FONT_TALL) {
            tall = f->height;
            best = at;
        }
    }
    return best;
}

static void fonts_scan(void)
{
    void *vat = NULL;
    const char *var;

    fonts_n = 0;
    while (fonts_n < MAX_FONTS && (var = ti_DetectVar(&vat, "FONTPACK", OS_TYPE_APPVAR))) {
        uint8_t h = ti_Open(var, "r");
        unsigned at;

        if (!h) continue;
        at = best_font(ti_GetDataPtr(h));
        ti_Close(h);
        if (!at) continue;
        strncpy(fonts[fonts_n].name, var, 8);
        fonts[fonts_n++].at = at;
    }
}

void plugins_scan(void)
{
    static const char letters[KINDS] = { 'T', 'A', 'H', 'M' };
    void *vat = NULL;
    const char *var;
    int i, k;

    fonts_scan();
    memset(count, 0, sizeof count);
    memset(HOOK_NAMES, 0, MAX_EACH * 9);
    while ((var = ti_DetectVar(&vat, "ATP", OS_TYPE_APPVAR))) {
        char head[PLUGIN_HEAD];
        uint8_t h = ti_Open(var, "r");
        unsigned got = h ? ti_Read(head, 1, sizeof head, h) : 0;

        if (h) ti_Close(h);
        if (got != sizeof head) continue;
        for (k = 0; k < KINDS; k++) {
            plugin_t *p;
            if (head[3] != letters[k] || count[k] == MAX_EACH) continue;
            p = &found[k][count[k]++];
            strncpy(p->var, var, 8);
            memcpy(p->name, head + 4, 8);
        }
    }
    for (i = 0; i < count[HOOK]; i++) strcpy(HOOK_NAMES + 9 * i, found[HOOK][i].var);
}

/* copies what follows the header to `to`; 0 if that is more than `max`, or it cannot */
static unsigned body(int kind, int i, void *to, unsigned max)
{
    uint8_t h;
    unsigned size;

    if (i < 0 || i >= count[kind] || !(h = ti_Open(found[kind][i].var, "r"))) return 0;
    size = ti_GetSize(h) - PLUGIN_HEAD;
    if (size > max || ti_Seek(PLUGIN_HEAD, SEEK_SET, h) == EOF || ti_Read(to, size, 1, h) != 1)
        size = 0;
    ti_Close(h);
    return size;
}

/* the hook looks for this one name, so that it has nothing to remember while atmOS is closed */
bool plugin_menus(void)
{
    int i;
    for (i = 0; i < count[MENU]; i++)
        if (!strcmp(found[MENU][i].var, "MENUS")) return true;
    return false;
}

int theme_count(void) { return count[THEME]; }
const char *theme_name(int i) { return found[THEME][i].name; }
bool theme_read(int i, void *look, unsigned size) { return body(THEME, i, look, size) == size; }

int font_count(void) { return fonts_n; }
const char *font_name(int i) { return fonts[i].name; }

/* copied out: a variable in RAM moves when another is saved */
const void *font_load(int i)
{
    static uint8_t *font;
    unsigned size;
    uint8_t h;
    bool ok;

    if (i < 0 || i >= fonts_n || !(h = ti_Open(fonts[i].name, "r"))) return NULL;
    if (!font) font = malloc(FONT_MAX);
    /* a font does not say how long it is: the rest of the pack, or as much as fits */
    size = ti_GetSize(h) - fonts[i].at;
    if (size > FONT_MAX) size = FONT_MAX;
    ok = ti_Seek((int)fonts[i].at, SEEK_SET, h) != EOF && ti_Read(font, size, 1, h) == 1;
    ti_Close(h);
    return ok ? font : NULL;
}

int plugin_app_count(void) { return count[APP]; }
const char *plugin_app_name(int i) { return found[APP][i].name; }

static void fill(int x, int y, int w, int h, uint8_t color)
{
    gfx_SetColor(color);
    gfx_FillRectangle(x, y, w, h);
}

static void show(int x, int y, int w, int h)
{
    gfx_BlitRectangle(gfx_buffer, (unsigned)x, (uint8_t)y, w, h);
}

static const api_t api = { text, text_right, text_width, row, card, over, hit, digit_hit,
                           fill, show };

/* The code goes into RAM that no variable is using, without telling TI-OS: nothing makes a
 * variable big enough to reach it while an app plugin is open. */
const app_t *plugin_app_load(int i)
{
    static int loaded = -1;             /* opened again, an app is as it was left */
    void *unused;
    size_t room = os_MemChk(&unused);
    uintptr_t end = (uintptr_t)unused + room;

    /* 1 KB to spare below, for what atmOS saves meanwhile */
    if ((uintptr_t)unused + 1024 > PLUGIN_BASE || end <= PLUGIN_BASE ||
        (i != loaded && !body(APP, i, (void *)PLUGIN_BASE, end - PLUGIN_BASE))) return NULL;
    loaded = i;
    return ((plugin_main_t)PLUGIN_BASE)(&api);
}
