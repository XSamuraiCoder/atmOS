/* atmOS 2 - what the pieces share. */
#ifndef ATMOS_H
#define ATMOS_H

#include <stdbool.h>
#include <stdint.h>

/* ---- the palette: colors follow the part of the day (sky.c). art.c also uses 20 and 22..30,
 * and the gradient takes 64..191. ---- */
enum {
    PAL_SKY = 1,        /* text straight on the sky */
    PAL_CARD,           /* the panels everything else sits on */
    PAL_INK,            /* text on a card */
    PAL_SOFT,           /* secondary text and lines on a card */
    PAL_SUN,            /* the highlight and the cursor */
    PAL_ON_SUN,         /* text on the highlight */
    PAL_BAD,            /* errors, low battery */
    PAL_GOOD            /* charge */
};

enum { LOOK_DYNAMIC, LOOK_LIGHT, LOOK_DARK };
typedef struct { uint8_t look, clock24, stock; } settings_t;      /* stock: TI-OS's own menus */
extern settings_t cfg;

/* ---- the one grid every screen uses ---- */
#define MARGIN  16
#define HEAD_H  32                      /* an app's title line */
#define ROW_H   24
#define LINE_W  (320 - 2 * MARGIN)

/* ---- sky ---- */
typedef struct { int now, rise, set; } sun_t;          /* minutes since midnight */
sun_t sun_today(void);
void sky_colors(void);
void sky_setup(void);                   /* once: the dithered rows */
void sky_draw(int y0, int y1);          /* rows y0 .. y1-1 of the gradient */

/* ---- drawing ---- */
void text(const char *s, int x, int y, uint8_t color);          /* y = top of the capitals */
void text_right(const char *s, int right, int y, uint8_t color);
int  text_width(const char *s);
/* a list row: a bar behind it when selected; text goes on it in the returned color */
uint8_t row(int y, int x, int w, int h, bool selected);
char *put_time(char *d, int minutes);   /* "14:05" or "2:05", per the setting */

/* ---- the pointer ---- */
extern int px, py;
bool over(int x, int y, int w, int h);
void card(int x, int y, int w, int h);          /* a rounded panel */

/* ---- keys ---- */
bool hit(int group, uint8_t bit);       /* true once per press of that keypad bit */
int  digit_hit(void);                   /* 0..9, or -1 */

/* ---- apps: each takes the whole screen ---- */
typedef struct {
    const char *name;
    void (*open)(void);
    void (*draw)(void);                 /* below the title line */
    bool (*input)(bool click);          /* every frame; true = draw again */
    bool (*back)(void);                 /* Clear: true = used, stay here */
    bool typing;                        /* Enter and 2nd are the app's, not a click */
    int (*hot)(void);                   /* which item is under the pointer, -1 none */
    void (*item)(int i, bool on);       /* repaint just that item, highlighted or not, and
                                         * copy it to the screen: the whole window is never
                                         * redrawn just because the pointer moved */
} app_t;
extern const app_t files_app, calc_app, notes_app, settings_app;

void menus_setting(void);                /* tell the TI-OS hooks which menus to show */
void run_program(const char *name, uint8_t type);               /* does not come back */

#endif
