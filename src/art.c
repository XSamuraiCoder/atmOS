/* art.c - pointers, icons and the charging bolt, drawn from the pictures below so they need no
 * image converter and follow the palette. */
#include <graphx.h>
#include <string.h>
#include "art.h"

#define INK    30                       /* black in every palette the shell sets up */
#define WHITE  20                       /* PAL_LABEL */
#define YELLOW 23

/* '#' outline, 'o' fill */
static const char *const cursor_art[CURSOR_COUNT][16] = {
    {   "#",
        "##",
        "#o#",
        "#oo#",
        "#ooo#",
        "#oooo#",
        "#ooooo#",
        "#oooooo#",
        "#ooooooo#",
        "#oooooooo#",
        "#ooooo#####",
        "#oo#oo#",
        "#o# #oo#",
        "##  #oo#",
        "     #oo#",
        "      ##" },
    {   "    ##",
        "   #oo#",
        "   #oo#",
        "   #oo#",
        "   #oo###",
        "   #oo#oo###",
        "   #oo#oo#oo#",
        "## #oo#oo#oo#",
        "#oo#oooooooo#",
        "#ooooooooooo#",
        " #oooooooooo#",
        "  #ooooooooo#",
        "  #oooooooo#",
        "   #ooooooo#",
        "    #oooooo#",
        "    ########" },
    {   "",
        "",
        "",
        "   ## ## ##",
        "  #oo#oo#oo##",
        "  #oo#oo#oo#o#",
        " ##oooooooooo#",
        "#oo#ooooooooo#",
        "#ooooooooooo#",
        " #oooooooooo#",
        "  #ooooooooo#",
        "   #ooooooo#",
        "    #oooooo#",
        "    ########" },
    {   "### ###",
        "#oo#oo#",
        "###o###",
        "  #o#",
        "  #o#",
        "  #o#",
        "  #o#",
        "  #o#",
        "  #o#",
        "  #o#",
        "  #o#",
        "  #o#",
        "###o###",
        "#oo#oo#",
        "### ###" }
};
static const uint8_t hot_spot[CURSOR_COUNT][2] = { { 0, 0 }, { 4, 0 }, { 6, 7 }, { 3, 7 } };

static void picture(const char *const *rows, int count, int x, int y, uint8_t ink, uint8_t fill)
{
    int r, c;
    for (r = 0; r < count && rows[r]; r++)
        for (c = 0; rows[r][c]; c++) {
            char p = rows[r][c];
            if (p == ' ' || p == '.') continue;
            gfx_SetColor(p == '#' ? ink : fill);
            gfx_SetPixel(x + c, y + r);
        }
}

void art_cursor(int kind, int x, int y)
{
    if (kind < 0 || kind >= CURSOR_COUNT) kind = CURSOR_ARROW;
    picture(cursor_art[kind], 16, x - hot_spot[kind][0], y - hot_spot[kind][1], INK, WHITE);
}

/* The dock's icons: 24 x 24 sprites, made by build/gen_icons.py */
#include "icons.inc"

bool art_icon(const char *name, int x, int y)
{
    const uint8_t *icon = !strcmp(name, "Files")    ? icon_files
                        : !strcmp(name, "Calc")     ? icon_calc
                        : !strcmp(name, "Notes")    ? icon_notes
                        : !strcmp(name, "Settings") ? icon_settings : NULL;
    if (!icon) return false;
    gfx_TransparentSprite((const gfx_sprite_t *)icon, x, y);
    return true;
}
