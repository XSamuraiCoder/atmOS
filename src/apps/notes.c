/* Notes: one pad. It starts in letters; alpha switches to digits, 2nd switches capitals, Del
 * erases, Enter starts a line. Saved when the window closes, in the AppVar ATM2NOTE. */
#include <stdlib.h>
#include <fileioc.h>
#include <graphx.h>
#include <keypadc.h>
#include "../atmos.h"

#define NOTE_VAR "ATM2NOTE"
#define NOTE_MAX 600
#define LINES    9

static char *note;                     /* NOTE_MAX + 1, on the heap */
static int length;
static bool digits, lower = true;

static void save(void)
{
    uint8_t h = ti_Open(NOTE_VAR, "w");
    if (!h) return;
    if (length) ti_Write(note, 1, (size_t)length, h);
    ti_Close(h);
}

static void open(void)
{
    uint8_t h;

    if (!note) note = malloc(NOTE_MAX + 1);
    h = ti_Open(NOTE_VAR, "r");
    length = 0;
    if (h) {
        length = (int)ti_Read(note, 1, NOTE_MAX, h);
        ti_Close(h);
    }
    note[length] = 0;
}

static void draw(void)
{
    char line[48];
    int i, n = 0, lines = 0, shown = 0, total = 1, skip, w = 0, width = 0;

    /* count the lines first, so that the end of a long note is the part on screen */
    for (i = 0; i < length; i++) {
        char one[2] = { note[i], 0 };
        if (note[i] != '\n') width += text_width(one);
        if (note[i] == '\n' || width > LINE_W - 8) { total++; width = 0; }
    }
    skip = total > LINES ? total - LINES : 0;
    for (i = 0, width = 0; i <= length; i++) {
        char one[2] = { i < length ? note[i] : 0, 0 };
        bool end = i == length || note[i] == '\n';
        if (!end) {
            line[n++] = note[i];
            width += text_width(one);
        }
        if (end || width > LINE_W - 8 || n == (int)sizeof line - 1) {
            line[n] = 0;
            if (lines++ >= skip) {
                text(line, MARGIN, 40 + shown * 18, PAL_INK);
                w = text_width(line);
                shown++;
            }
            n = 0;
            width = 0;
        }
    }
    gfx_SetColor(PAL_SUN);
    gfx_FillRectangle(MARGIN + 1 + w, 38 + (shown ? shown - 1 : 0) * 18, 2, 12);
    text(digits ? "123.  alpha: letters" : lower ? "abc.  2nd: ABC, alpha: 123" : "ABC.  2nd: abc, alpha: 123",
         MARGIN, 216, PAL_SOFT);
}

static void add(char c)
{
    if (length < NOTE_MAX) { note[length++] = c; note[length] = 0; }
}

static bool input(bool click)
{
    (void)click;
    static const char *const letters[5] = {       /* groups 2..6, bits 1..6 */
        "XSNIDA", " YTOJEB", " ZUPKFC", "  VQLG", "  WRMH"
    };
    static const uint8_t first_bit[5] = { 1, 0, 0, 0, 0 };
    static const char *const numbers[3] = { "0147", ".258", "-369" };       /* groups 3..5 */
    bool used = false;
    int g, b;

    if (hit(2, kb_Alpha)) { digits = !digits; used = true; }
    if (hit(1, kb_2nd)) { lower = !lower; used = true; }
    if (hit(1, kb_Del)) { if (length) note[--length] = 0; used = true; }
    if (hit(6, kb_Enter)) { add('\n'); used = true; }
    if (digits) {
        for (g = 0; g < 3; g++)
            for (b = 0; b < 4; b++)
                if (hit(3 + g, (uint8_t)(1u << b))) { add(numbers[g][b]); used = true; }
    } else {
        for (g = 0; g < 5; g++)
            for (b = 0; letters[g][b]; b++)
                if (letters[g][b] != ' ' && hit(2 + g, (uint8_t)(1u << (b + first_bit[g])))) {
                    add((char)(letters[g][b] + (lower ? 'a' - 'A' : 0)));
                    used = true;
                }
        if (hit(3, 1)) { add(' '); used = true; }                /* the 0 key */
    }
    if (used) save();                   /* however the window is closed, it is kept */
    return used;
}

const app_t notes_app = { "Notes", open, draw, input, 0, true, 0, 0 };
