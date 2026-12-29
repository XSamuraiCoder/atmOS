#ifndef SHELL_ART_H
#define SHELL_ART_H

#include <stdbool.h>
#include <stdint.h>

/* The shell's hand drawn art: pointers, dock icons, the charging bolt. */

enum { CURSOR_ARROW, CURSOR_HAND, CURSOR_FIST, CURSOR_TEXT, CURSOR_COUNT };

/* how far a pointer reaches around its hot spot, for repainting what was under it */
#define CURSOR_LEFT  7
#define CURSOR_UP    8
#define CURSOR_RIGHT 12
#define CURSOR_DOWN  16

void art_cursor(int kind, int x, int y);
/* A 24 x 24 dock icon for the app called `name`; false when there is none for that name. */
bool art_icon(const char *name, int x, int y);
#endif
