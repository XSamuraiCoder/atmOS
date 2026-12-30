/* Settings: up and down pick a line, left and right change it. */
#include <graphx.h>
#include "../atmos.h"

#define ROWS 3
#define ROW_Y(i) (36 + (i) * 32)
static const char *const titles[ROWS] = { "Colors", "Clock", "TI-OS menus" };
static const char *const choices[ROWS][3] = {
    { "Follow the sun", "Light", "Dark" }, { "12-hour", "24-hour" }, { "atmOS", "TI-OS" }
};
static const uint8_t counts[ROWS] = { 3, 2, 2 };

static uint8_t *value(int i)
{
    return i == 0 ? &cfg.look : i == 1 ? &cfg.clock24 : &cfg.stock;
}

static int under(void)
{
    int i;
    for (i = 0; i < ROWS; i++)
        if (over(8, ROW_Y(i), 304, 28)) return i;
    return -1;
}

static void paint(int i, bool on)
{
    int y = ROW_Y(i);
    uint8_t ink = on ? PAL_ON_SUN : PAL_INK;
    card(8, y, 304, 28);
    if (on) {
        gfx_SetColor(PAL_SUN);
        gfx_FillRectangle(10, y, 300, 28);
        gfx_FillRectangle(8, y + 2, 304, 24);
    }
    text(titles[i], 20, y + 10, ink);
    text_right(choices[i][*value(i)], 300, y + 10, ink);
}

static void item(int i, bool on)
{
    sky_draw(ROW_Y(i), ROW_Y(i) + 28);
    paint(i, on);
    gfx_BlitRectangle(gfx_buffer, 8, ROW_Y(i), 304, 28);
}

static void draw(void)
{
    int i, hot = under();
    for (i = 0; i < ROWS; i++) paint(i, i == hot);
    card(8, 138, 304, 24);
    text("Click a line to change it.", 20, 146, PAL_SOFT);
}

static bool input(bool click)
{
    int i = under();
    uint8_t *v;
    if (!click || i < 0) return false;
    v = value(i);
    *v = (uint8_t)((*v + 1) % counts[i]);
    if (i == 0) sky_colors();               /* seen at once */
    if (i == 2) menus_setting();
    return true;
}

const app_t settings_app = { "Settings", 0, draw, input, 0, false, under, item };
