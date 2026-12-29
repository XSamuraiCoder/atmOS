/* Settings: up and down pick a line, left and right change it. */
#include <graphx.h>
#include "../atmos.h"

#define ROWS 2
static const char *const titles[ROWS] = { "Colors", "Clock" };
static const char *const choices[ROWS][3] = {
    { "Follow the sun", "Light", "Dark" }, { "12-hour", "24-hour" }
};
static const uint8_t counts[ROWS] = { 3, 2 };

static uint8_t *value(int i)
{
    return i == 0 ? &cfg.look : &cfg.clock24;
}

static int under(void)
{
    int i;
    for (i = 0; i < ROWS; i++)
        if (over(MARGIN - 6, 36 + i * ROW_H, LINE_W + 12, ROW_H)) return i;
    return -1;
}

static void paint(int i, bool on)
{
    int y = 36 + i * ROW_H;
    uint8_t ink;
    gfx_SetColor(PAL_CARD);
    gfx_FillRectangle(MARGIN - 6, y, LINE_W + 12, ROW_H - 2);
    ink = row(y, on);
    text(titles[i], MARGIN, y + 7, ink);
    text_right(choices[i][*value(i)], 320 - MARGIN, y + 7, ink);
}

static void item(int i, bool on)
{
    paint(i, on);
    gfx_BlitRectangle(gfx_buffer, MARGIN - 6, 36 + i * ROW_H, LINE_W + 12, ROW_H - 2);
}

static void draw(void)
{
    int i, hot = under();
    for (i = 0; i < ROWS; i++) paint(i, i == hot);
    text("Click a line to change it.", MARGIN, 214, PAL_SOFT);
}

static bool input(bool click)
{
    int i = under();
    uint8_t *v;
    if (!click || i < 0) return false;
    v = value(i);
    *v = (uint8_t)((*v + 1) % counts[i]);
    if (i == 0) sky_colors();               /* seen at once */
    return true;
}

const app_t settings_app = { "Settings", 0, draw, input, 0, false, under, item };
