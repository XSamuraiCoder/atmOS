/* sky.c - the atmosphere: a gradient sky whose colors follow today's sun. */
#include <graphx.h>
#include <stdlib.h>
#include <string.h>
#include <sys/rtc.h>
#include "atmos.h"
#include "plugins.h"

/* Sunrise and sunset in minutes, the middle of each month, at about 40 degrees north in standard
 * time. The calculator knows no location and no summer time, so this is close, not exact. */
static const uint16_t sunrise[12] = { 440, 415, 375, 330, 295, 275, 285, 315, 345, 375, 410, 435 };
static const uint16_t sunset[12]  = { 1020, 1055, 1085, 1115, 1145, 1170, 1170, 1140, 1095,
                                      1045, 1010, 995 };

sun_t sun_today(void)
{
    uint8_t sec, min, hour, day, month;
    uint16_t year;
    sun_t s;

    boot_GetTime(&sec, &min, &hour);
    boot_GetDate(&day, &month, &year);
    if (month < 1 || month > 12) month = 3;
    s.now = hour * 60 + min;
    s.rise = sunrise[month - 1];
    s.set = sunset[month - 1];
    return s;
}

typedef struct { uint8_t r, g, b; } rgb_t;
/* five stops of sky, top to bottom, then the cards and what is written on them */
typedef struct { rgb_t stop[5], card, ink, soft, sun, on_sun; } look_t;

static const look_t looks[4] = {
    {   /* night */
        { { 3, 5, 22 }, { 12, 16, 54 }, { 34, 32, 90 }, { 74, 52, 118 }, { 130, 82, 132 } },
        { 26, 26, 58 }, { 234, 236, 255 }, { 142, 146, 196 }, { 162, 150, 255 }, { 18, 14, 52 } },
    {   /* dawn */
        { { 38, 46, 108 }, { 90, 82, 156 }, { 178, 108, 158 }, { 244, 140, 136 }, { 255, 214, 150 } },
        { 255, 246, 240 }, { 62, 34, 68 }, { 150, 108, 140 }, { 236, 104, 108 }, { 255, 255, 255 } },
    {   /* day */
        { { 10, 58, 164 }, { 26, 98, 208 }, { 64, 146, 234 }, { 136, 196, 246 }, { 222, 242, 250 } },
        { 255, 255, 255 }, { 20, 40, 82 }, { 108, 130, 168 }, { 34, 112, 236 }, { 255, 255, 255 } },
    {   /* dusk */
        { { 16, 12, 56 }, { 64, 30, 102 }, { 144, 46, 112 }, { 232, 88, 96 }, { 255, 188, 92 } },
        { 44, 22, 56 }, { 255, 236, 228 }, { 196, 144, 184 }, { 255, 132, 92 }, { 46, 14, 34 } }
};

#define GRAD0  64

#define GRAD_N 128

static int part(sun_t s)
{
    if (s.now < s.rise - 40 || s.now >= s.set + 40) return 0;
    if (s.now < s.rise + 60) return 1;
    if (s.now < s.set - 60) return 2;
    return 3;
}

static void set(int slot, rgb_t c)
{
    gfx_palette[slot] = gfx_RGBTo1555(c.r, c.g, c.b);
}

void sky_colors(void)
{
    static look_t theme;                /* a theme plugin's bytes are a look_t */
    const look_t *l = &looks[cfg.look == LOOK_LIGHT ? 2 : cfg.look == LOOK_DARK ? 0
                                                        : part(sun_today())];
    static const rgb_t art[] = {        /* 22 .. 30, what art.c draws with */
        { 255, 95, 86 }, { 255, 189, 46 }, { 39, 201, 63 }, { 10, 132, 255 },
        { 191, 90, 242 }, { 60, 190, 235 }, { 255, 159, 10 }, { 142, 142, 147 }, { 0, 0, 0 }
    };
    int i;

    if (cfg.look > LOOK_DARK && theme_read(cfg.look - LOOK_DARK - 1, &theme, sizeof theme))
        l = &theme;
    for (i = 0; i < GRAD_N; i++) {
        int at = i * 4, k = at / (GRAD_N - 1), f = at % (GRAD_N - 1);
        rgb_t a = l->stop[k], b = l->stop[k < 4 ? k + 1 : 4];
        set(GRAD0 + i, (rgb_t){ (uint8_t)(a.r + ((int)b.r - a.r) * f / (GRAD_N - 1)),
                                (uint8_t)(a.g + ((int)b.g - a.g) * f / (GRAD_N - 1)),
                                (uint8_t)(a.b + ((int)b.b - a.b) * f / (GRAD_N - 1)) });
    }
    for (i = 0; i < 9; i++) set(22 + i, art[i]);
    {   /* 31 .. 41, the icons' shades (build/gen_icons.py) */
        static const rgb_t shade[] = {
            { 38, 104, 214 }, { 98, 176, 255 }, { 176, 214, 255 }, { 66, 72, 96 },
            { 104, 112, 142 }, { 196, 236, 196 }, { 255, 150, 56 }, { 214, 220, 232 },
            { 150, 160, 184 }, { 236, 86, 78 }, { 255, 222, 120 }
        };
        for (i = 0; i < 11; i++) set(31 + i, shade[i]);
    }
    set(20, (rgb_t){ 255, 255, 255 });
    for (i = 0; i < 64; i++)        /* 192 .. 255: colors for programs' own icons */
        set(192 + i, (rgb_t){ (uint8_t)(i / 16 * 85), (uint8_t)(i / 4 % 4 * 85),
                              (uint8_t)(i % 4 * 85) });
    set(PAL_SKY, (rgb_t){ 255, 255, 255 });
    set(PAL_CARD, l->card);
    set(PAL_INK, l->ink);
    set(PAL_SOFT, l->soft);
    set(PAL_SUN, l->sun);
    set(PAL_ON_SUN, l->on_sun);
    set(PAL_BAD, (rgb_t){ 255, 90, 80 });
    set(PAL_GOOD, (rgb_t){ 60, 200, 100 });
}

/* The screen's colors have only 32 levels each, so a plain ramp shows bands. An 8x8 ordered
 * dither that reaches a few steps to either side melts them. Each row repeats every 8 pixels, so
 * the 8 are worked out once, at the start, and drawing only copies them. */
static uint8_t (*tile)[8];             /* [240][8], on the heap to keep the app small */

void sky_setup(void)
{
    static const uint8_t bayer[8][8] = {
        { 0, 32, 8, 40, 2, 34, 10, 42 },     { 48, 16, 56, 24, 50, 18, 58, 26 },
        { 12, 44, 4, 36, 14, 46, 6, 38 },    { 60, 28, 52, 20, 62, 30, 54, 22 },
        { 3, 35, 11, 43, 1, 33, 9, 41 },     { 51, 19, 59, 27, 49, 17, 57, 25 },
        { 15, 47, 7, 39, 13, 45, 5, 37 },    { 63, 31, 55, 23, 61, 29, 53, 21 }
    };
    int y, x;

    tile = malloc(240 * sizeof *tile);
    for (y = 0; y < 240; y++) {
        int q = (int)((long)y * (GRAD_N - 1) * 64 / 239);
        for (x = 0; x < 8; x++) {
            int i = (q + ((int)bayer[y & 7][x] - 32) * 9) / 64;
            tile[y][x] = (uint8_t)(GRAD0 + (i < 0 ? 0 : i >= GRAD_N ? GRAD_N - 1 : i));
        }
    }
}

/* one row of sky, only its "w" pixels at either edge */
void sky_sides(int y, int w)
{
    gfx_Wait();
    memcpy(&gfx_vbuffer[y][0], tile[y], (size_t)w);
    memcpy(&gfx_vbuffer[y][320 - w], &tile[y][(320 - w) & 7], (size_t)w);   /* in step with the tile */
}

void sky_draw(int y0, int y1)
{
    uint8_t *line;
    int y, n;

    gfx_Wait();
    line = &gfx_vbuffer[y0][0];
    for (y = y0; y < y1; y++, line += 320) {
        memcpy(line, tile[y], 8);
        for (n = 8; n < 320; n *= 2) memcpy(line + n, line, (size_t)(n < 320 - n ? n : 320 - n));
    }
}
