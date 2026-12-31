/* atmOS 2 - what a plugin shares with atmOS. A plugin is an AppVar that begins
 *     "ATP", a kind: 'T' theme, 'A' app, 'H' hook,  then a name of 9 bytes, 0 padded
 * and atmOS finds it by that. What follows depends on the kind (see plugins/). */
#ifndef ATMOS_PLUGIN_H
#define ATMOS_PLUGIN_H

#include <stdbool.h>
#include <stdint.h>

#define PLUGIN_HEAD 13
#define PLUGIN_BASE 0xD30100            /* where an app's code is loaded: in free RAM */

/* the palette: colors follow the part of the day, or the theme */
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

/* the one grid every screen uses */
#define MARGIN  16
#define HEAD_H  32                      /* an app's title line */
#define ROW_H   24
#define LINE_W  (320 - 2 * MARGIN)

/* an app takes the whole screen. draw, input and name are needed; the rest may be 0 */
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

/* what an app plugin can call. New entries go at the end. */
typedef struct {
    void (*text)(const char *s, int x, int y, uint8_t color);     /* y = top of the capitals */
    void (*text_right)(const char *s, int right, int y, uint8_t color);
    int (*text_width)(const char *s);
    uint8_t (*row)(int y, int x, int w, int h, bool selected);    /* returns the text color */
    void (*card)(int x, int y, int w, int h);
    bool (*over)(int x, int y, int w, int h);                     /* the pointer is there */
    bool (*hit)(int group, uint8_t bit);
    int (*digit_hit)(void);
    void (*fill)(int x, int y, int w, int h, uint8_t color);
    void (*show)(int x, int y, int w, int h);                     /* for item() */
} api_t;

/* an app plugin's first function, in section ".entry" */
typedef const app_t *(*plugin_main_t)(const api_t *api);

#endif
