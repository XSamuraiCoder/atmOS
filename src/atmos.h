/* atmOS 2 - what the pieces share. */
#ifndef ATMOS_H
#define ATMOS_H

#include <stdbool.h>
#include <stdint.h>
#include "atmos_plugin.h"

/* ---- the palette (atmos_plugin.h). art.c also uses 20 and 22..30, and the gradient takes
 * 64..191. A look past LOOK_DARK is a theme plugin. ---- */
enum { LOOK_DYNAMIC, LOOK_LIGHT, LOOK_DARK };
typedef struct { uint8_t look, clock24, stock, font; } settings_t;    /* stock: TI-OS's menus */
extern settings_t cfg;

/* ---- sky ---- */
typedef struct { int now, rise, set; } sun_t;          /* minutes since midnight */
sun_t sun_today(void);
void sky_colors(void);
void sky_setup(void);                   /* once: the dithered rows */
void sky_draw(int y0, int y1);          /* rows y0 .. y1-1 of the gradient */
void sky_sides(int y, int w);             /* only the w pixels at each side of a row */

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

/* ---- apps: each takes the whole screen (app_t, atmos_plugin.h) ---- */
extern const app_t files_app, notes_app, settings_app;

void ui_font(int which);                 /* text() in: 0 the built-in face, else a font pack */
void menus_setting(void);                /* tell the TI-OS hooks which menus to show */
void run_app(const char *name);                                  /* a Flash App, likewise */
void run_program(const char *name, uint8_t type);               /* does not come back */

#endif
