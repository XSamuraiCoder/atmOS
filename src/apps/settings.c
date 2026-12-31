/* Settings: a line for each setting; clicking one lists its choices. Clear goes back. */
#include <graphx.h>
#include "../atmos.h"
#include "../plugins.h"

#define SETTINGS 4
enum { COLORS, FONT, CLOCK, MENUS };
static const char *const titles[SETTINGS] = { "Colors", "Font", "Clock", "TI-OS menus" };

static int page = -1;                   /* whose choices are listed; -1 = the settings */

static uint8_t *value(int s)
{
    return s == COLORS ? &cfg.look : s == FONT ? &cfg.font
         : s == CLOCK ? &cfg.clock24 : &cfg.stock;
}

static int choices(int s)
{
    return s == COLORS ? 3 + theme_count() : s == FONT ? 1 + font_count() : 2;
}

static const char *choice(int s, int c)
{
    static const char *const looks[] = { "Follow the sun", "Light", "Dark" };
    if (s == COLORS) return c < 3 ? looks[c] : theme_name(c - 3);
    if (s == FONT) return c ? font_name(c - 1) : "Pixel";
    if (s == CLOCK) return c ? "24-hour" : "12-hour";
    return c ? "TI-OS" : "atmOS";
}

/* the last line, TI-OS menus, is only there with a plugin that draws them */
static int rows(void)  { return page < 0 ? SETTINGS - !plugin_menus() : choices(page); }
static int row_y(int i) { return page < 0 ? 36 + i * 28 : 56 + i * 22; }
static int row_h(void)  { return page < 0 ? 26 : 22; }

static int under(void)
{
    int i;
    for (i = 0; i < rows(); i++)
        if (over(12, row_y(i), 296, row_h())) return i;
    return -1;
}

static void paint(int i, bool on)
{
    int y = row_y(i), h = row_h(), t = y + h / 2 - 4;
    uint8_t ink;

    gfx_SetColor(PAL_CARD);
    gfx_FillRectangle(12, y, 296, h);
    ink = row(y, 12, 296, h, on);
    if (page < 0) {
        text(titles[i], 20, t, ink);
        text_right(choice(i, *value(i)), 284, t, ink);
        text(">", 292, t, ink);
    } else {
        if (page == FONT) ui_font(i);                   /* each name in its own face */
        text(choice(page, i), 36, t, ink);
        if (page == FONT) ui_font(cfg.font);
        if (i == *value(page)) {                        /* the one in use */
            gfx_SetColor(ink);
            gfx_FillCircle(24, y + h / 2, 3);
        }
    }
}

static void item(int i, bool on)
{
    paint(i, on);
    gfx_BlitRectangle(gfx_buffer, 12, row_y(i), 296, row_h());
}

static void open(void)
{
    page = -1;
}

static void draw(void)
{
    int i, hot = under();
    if (page >= 0) text(titles[page], 20, 40, PAL_SOFT);
    for (i = 0; i < rows(); i++) paint(i, i == hot);
}

static bool back(void)
{
    if (page < 0) return false;
    page = -1;
    return true;
}

static bool input(bool click)
{
    int i = under();

    if (!click || i < 0) return false;
    if (page < 0) {
        page = i;
        return true;
    }
    *value(page) = (uint8_t)i;
    if (page == COLORS) sky_colors();               /* seen at once */
    if (page == FONT) ui_font(cfg.font);
    if (page == MENUS) menus_setting();
    return true;
}

const app_t settings_app = { "Settings", open, draw, input, back, false, under, item };
