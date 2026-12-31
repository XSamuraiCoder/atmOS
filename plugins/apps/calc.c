/* Calc: the TI-OS home screen in a window. The keys do what they do there (2nd and alpha
 * included) and TI-OS itself works out the answer, so modes, variables and Ans are the same.
 * Enter runs the line, Enter on an empty line runs the last one, 2nd Enter brings it back, Del
 * erases, Clear empties the line, then the screen, then closes. */
#include <keypadc.h>
#include <string.h>
#include <ti/real.h>
#include <ti/vars.h>
#include "atmos_plugin.h"

__attribute__((section(".header"), used)) static const char header[PLUGIN_HEAD] = "ATPACalc";

static const api_t *os;

static char *put(char *d, const char *s)
{
    while (*s) *d++ = *s++;
    *d = 0;
    return d;
}

#define MAX_TOKENS 40
#define HISTORY    6
#define ANSWER     44
#define COLS_PX    290

static struct entry {
    uint8_t tokens[MAX_TOKENS];
    uint8_t length;
    bool    failed;
    char    answer[ANSWER];
} history[HISTORY];
static int count;
static uint8_t line[MAX_TOKENS];        /* one byte per token; e is stored as E_TOKEN */
static int length;
static bool second, alpha, locked;      /* 2nd then alpha locks alpha, as on the calculator */

#define E_TOKEN 0x01                    /* stands for the two byte token BB 31 */
#define FRAC_BAR 0x04                   /* and this for EF 2E, the n/d fraction bar */
#define TO_DEC  0x02                    /* TI's own tokens for the two conversions: how the */
#define TO_FRAC 0x03                    /* answer is shown, so they are not evaluated */

/* key (group, bit) -> token, plain and after 2nd */
static const struct key { uint8_t group, bit, plain, shifted; } keymap[] = {
    { 3, 0, '0', 0 }, { 3, 1, '1', 0 }, { 3, 2, '4', 0 }, { 3, 3, '7', 0 },
    { 4, 0, 0x3A, 0 }, { 4, 1, '2', 0 }, { 4, 2, '5', 0 }, { 4, 3, '8', 0 },
    { 5, 0, 0xB0, 0x72 }, { 5, 1, '3', 0 }, { 5, 2, '6', 0 }, { 5, 3, '9', 0 },
    { 4, 4, 0x10, 0x08 }, { 5, 4, 0x11, 0x09 },                   /* ( { and ) } */
    { 3, 4, 0x2B, 0x3B },                                         /* , EE */
    { 6, 1, 0x70, 0 }, { 6, 2, 0x71, 0 }, { 6, 3, 0x82, 0 },
    { 6, 4, 0x83, E_TOKEN }, { 6, 5, 0xF0, 0xAC },                /* / e and ^ pi */
    { 2, 2, 0xBE, 0xBF }, { 2, 3, 0xC0, 0xC1 },                   /* ln e^(, log 10^( */
    { 2, 4, 0x0D, 0xBC }, { 2, 5, 0x0C, 0 },                      /* x^2 sqrt(, x^-1 */
    { 3, 5, 0xC2, 0xC3 }, { 4, 5, 0xC4, 0xC5 }, { 5, 5, 0xC6, 0xC7 },
    { 3, 7, 'X', 0 }
};

/* alpha letters sit on the same keys as on the calculator */
static const struct { uint8_t group, bit; char letter; } letters[] = {
    { 2, 6, 'A' }, { 3, 6, 'B' }, { 4, 6, 'C' }, { 2, 5, 'D' }, { 3, 5, 'E' }, { 4, 5, 'F' },
    { 5, 5, 'G' }, { 6, 5, 'H' }, { 2, 4, 'I' }, { 3, 4, 'J' }, { 4, 4, 'K' }, { 5, 4, 'L' },
    { 6, 4, 'M' }, { 2, 3, 'N' }, { 3, 3, 'O' }, { 4, 3, 'P' }, { 5, 3, 'Q' }, { 6, 3, 'R' },
    { 2, 2, 'S' }, { 3, 2, 'T' }, { 4, 2, 'U' }, { 5, 2, 'V' }, { 6, 2, 'W' }, { 2, 1, 'X' },
    { 3, 1, 'Y' }, { 4, 1, 'Z' }, { 5, 1, 0x5B }                  /* theta, over the 3 */
};

/* what alpha gives on the keys that carry no letter: space, : ? and " */
static const struct { uint8_t group, bit, token; } marks[] = {
    { 3, 0, 0x29 }, { 4, 0, 0x3E }, { 5, 0, 0xAF }, { 6, 1, 0x2A }
};

static const char *token_text(uint8_t t)
{
    static char one[2];
    switch (t) {
    case 0x5B: return "\x7f";     case FRAC_BAR: return "\x81";
    case TO_DEC: return ">Dec";   case TO_FRAC: return ">Frac";
    case 0x0F: return "^3";       case 0xBD: return "cube root(";
    case 0x29: return " ";        case 0x3E: return ":";        case 0xAF: return "?";
    case 0x2A: return "\"";      case 0x3A: return ".";        case 0xB0: return "-";        case 0x72: return "Ans";
    case 0x08: return "{";        case 0x09: return "}";        case 0x10: return "(";
    case 0x11: return ")";        case 0x2B: return ",";        case 0x3B: return "E";
    case 0x70: return "+";        case 0x71: return " - ";      case 0x82: return "*";
    case 0x83: return "/";        case 0xF0: return "^";        case 0xAC: return "pi";
    case E_TOKEN: return "e";     case 0xBE: return "ln(";      case 0xBF: return "e^(";
    case 0xC0: return "log(";     case 0xC1: return "10^(";     case 0x0D: return "^2";
    case 0xBC: return "sqrt(";    case 0x0C: return "^-1";      case 0xB2: return "abs(";
    case 0x2D: return "!";        case 0xC2: return "sin(";     case 0xC3: return "asin(";
    case 0xC4: return "cos(";     case 0xC5: return "acos(";    case 0xC6: return "tan(";
    case 0xC7: return "atan(";
    default:
        one[0] = (char)t; one[1] = 0;
        return one;
    }
}

/* the line as text, keeping its end when it is wider than the window */
static void spell(char *out, const uint8_t *tokens, int n)
{
    static char whole[MAX_TOKENS * 5 + 1];
    char *d = whole, *s = whole;
    int i;
    *d = 0;
    for (i = 0; i < n; i++) d = put(d, token_text(tokens[i]));
    while (*s && os->text_width(s) > LINE_W) s++;
    for (i = 0; i < 63 && s[i]; i++) out[i] = s[i];
    out[i] = 0;
}

static const char *error_name(int e)
{
    static const char *const names[] = {
        "ERROR", "ERR: OVERFLOW", "ERR: DIVIDE BY 0", "ERR: SINGULAR MAT", "ERR: DOMAIN",
        "ERR: INCREMENT", "ERR: BREAK", "ERR: NONREAL ANSWERS", "ERR: SYNTAX",
        "ERR: DATA TYPE", "ERR: ARGUMENT", "ERR: DIM MISMATCH", "ERR: INVALID DIM",
        "ERR: UNDEFINED", "ERR: MEMORY", "ERR: INVALID"
    };
    return names[e > 0 && e < 16 ? e : 0];
}

/* ---------- TI-OS works it out ---------- */
static char *out;

static void add_text(const char *s)
{
    size_t n = strlen(out);
    while (*s && n < ANSWER - 1) {
        char c = *s++;
        out[n++] = c == 0x1A ? '-' : c == 0x1B ? 'E' : c;       /* TI's minus and exponent */
    }
    out[n] = 0;
}

static void add_real(const real_t *r)
{
    char s[32];
    os_RealToStr(s, r, 0, 1, -1);
    add_text(s);
}

static void add_complex(const real_t *re, const real_t *im)
{
    add_real(re);
    if (os_RealToFloat(im) >= 0) add_text("+");
    add_real(im);
    add_text("i");
}

/* a decimal as p/q with q up to 9999, when it is one to the precision to hand */
static bool add_fraction(float x)
{
    float rest = x < 0 ? -x : x, value = rest;
    long p0 = 0, q0 = 1, p1 = 1, q1 = 0;
    char s[24], *d = s;
    int i;

    if (value > 100000.0f) return false;
    for (i = 0; i < 16; i++) {
        long whole = (long)rest, p = whole * p1 + p0, q = whole * q1 + q0;
        float off;
        if (q > 9999) return false;
        p0 = p1; q0 = q1; p1 = p; q1 = q;
        off = (float)p / (float)q - value;
        if (off < 0) off = -off;
        if (off <= value * 0.000001f) break;
        if (rest - (float)whole < 0.000001f) return false;
        rest = 1 / (rest - (float)whole);
    }
    if (i == 16 || q1 < 2) return false;        /* a whole number stays as it is */
    {
        char t[12];
        long n = p1;
        int k = 0;
        if (x < 0) *d++ = '-';
        do { t[k++] = (char)('0' + n % 10); n /= 10; } while (n);
        while (k) *d++ = t[--k];
        *d++ = '/';
        n = q1;
        do { t[k++] = (char)('0' + n % 10); n /= 10; } while (n);
        while (k) *d++ = t[--k];
        *d = 0;
    }
    add_text(s);
    return true;
}

/* 0 and the answer as text, or the OS error number */
static int evaluate(const uint8_t *tokens, int length, char *answer, bool fraction)
{
    uint8_t type, *data;
    unsigned n, i;
    int error = os_Eval(tokens, (size_t)length);

    out = answer;
    out[0] = 0;
    if (error) return error & 0x7F;
    data = os_GetAnsData(&type);
    if (!data) return 0;
    type &= 0x3F;
    if (type >= OS_TYPE_REALFRAC) {             /* the OS kept it exact: ask for the decimal */
        static const uint8_t decimal[] = { 0x72, 0x70, '0', 0x3A };     /* Ans+0. */
        if (os_Eval(decimal, sizeof decimal)) return 0;
        data = os_GetAnsData(&type);
        if (!data) return 0;
        type &= 0x3F;
    }
    if (type == OS_TYPE_REAL) {
        if (!fraction || !add_fraction(os_RealToFloat((const real_t *)data)))
            add_real((const real_t *)data);
    } else if (type == OS_TYPE_CPLX) {
        add_complex((const real_t *)data, (const real_t *)data + 1);
    } else if (type == OS_TYPE_REAL_LIST || type == OS_TYPE_CPLX_LIST) {
        const real_t *item = (const real_t *)(data + 2);
        n = data[0] | (unsigned)data[1] << 8;
        add_text("{");
        for (i = 0; i < n && strlen(out) < ANSWER - 2; i++) {
            if (i) add_text(" ");
            if (type == OS_TYPE_CPLX_LIST) add_complex(item + 2 * i, item + 2 * i + 1);
            else add_real(item + i);
        }
        add_text("}");
    } else {
        add_text(type == OS_TYPE_MATRIX ? "[matrix]" : "Done");
    }
    return 0;
}

static void run(void)
{
    static uint8_t expanded[MAX_TOKENS * 2];
    struct entry *h;
    int i, n = 0, error;
    bool fraction = false, decimal = false;

    if (!length) {                      /* Enter again: the last line once more */
        if (!count) return;
        length = history[count - 1].length;
        for (i = 0; i < length; i++) line[i] = history[count - 1].tokens[i];
    }
    for (i = 0; i < length; i++) {
        if (line[i] == E_TOKEN) { expanded[n++] = 0xBB; expanded[n++] = 0x31; }
        else if (line[i] == FRAC_BAR) { expanded[n++] = 0xEF; expanded[n++] = 0x2E; fraction = true; }
        else if (line[i] == TO_FRAC) fraction = true;
        else if (line[i] == TO_DEC) decimal = true;
        else expanded[n++] = line[i];
    }
    if (count == HISTORY) {
        uint8_t *to = (uint8_t *)history;
        const uint8_t *from = (const uint8_t *)&history[1];
        for (i = 0; i < (int)(sizeof history - sizeof *history); i++) to[i] = from[i];
        count--;
    }
    h = &history[count++];
    h->length = (uint8_t)length;
    for (i = 0; i < length; i++) h->tokens[i] = line[i];
    error = evaluate(expanded, n, h->answer, fraction && !decimal);
    h->failed = error != 0;
    if (error) put(h->answer, error_name(error));
    length = 0;
}

static void add(uint8_t token)
{
    /* like the home screen: an operator on an empty line continues from Ans */
    if (!length && count && (token == 0x70 || token == 0x71 || token == 0x82 ||
        token == 0x83 || token == 0xF0 || token == 0x0D || token == 0x0C ||
        token == TO_FRAC || token == TO_DEC || token == 0x0F))
        line[length++] = 0x72;
    if (length < MAX_TOKENS) line[length++] = token;
}

/* the math key: pick by number */
static const struct { uint8_t token; const char *label; } menu_items[] = {
    { TO_FRAC, "1   to fraction" }, { TO_DEC, "2   to decimal" }, { 0xB2, "3   absolute value" },
    { 0x0F, "4   cube" }, { 0xBD, "5   cube root" }, { 0x2D, "6   factorial" }
};
static bool menu;
static int top_from = -1;               /* a _/_ waiting for its top: where the top starts */

/* alpha X,T,theta,n or y=: after a number, the bar; with nothing before it, the empty template
 * _/_ : type the top, press down (or the key again), type the bottom */
static void fraction_key(void)
{
    uint8_t last = length ? line[length - 1] : 0;
    bool number = (last >= '0' && last <= '9') || (last >= 'A' && last <= 'Z') || last == 0x3A ||
                  last == 0x11 || last == 0x72 || last == 0xAC;

    if (top_from >= 0) {
        if (length > top_from) { add(FRAC_BAR); top_from = -1; }
    } else if (number) {
        add(FRAC_BAR);
    } else {
        top_from = length;
    }
}

static void draw(void)
{
    char s[64];
    int i, bottom = 206, at, first;

    if (second || alpha)                        /* inside the card, which is what gets redrawn */
        os->text_right(second ? "2nd" : locked ? "alpha lock" : "alpha", 320 - MARGIN, 36, PAL_SUN);
    first = count > 4 ? count - 4 : 0;          /* newest at the bottom */
    at = bottom - (count - first) * 34;
    for (i = first; i < count; i++, at += 34) {
        spell(s, history[i].tokens, history[i].length);
        os->text(s, MARGIN, at + 4, PAL_SOFT);
        os->text_right(history[i].answer, 320 - MARGIN, at + 19,
                   history[i].failed ? PAL_BAD : PAL_INK);
    }
    os->fill(MARGIN, bottom, LINE_W, 1, PAL_SOFT);
    spell(s, line, length);
    if (top_from >= 0) {                /* what is still to be typed */
        char *end = s + strlen(s);
        put(end, length > top_from ? "\x81_" : "_\x81_");
    }
    os->text(s, MARGIN, bottom + 9, PAL_INK);
    os->fill(MARGIN + 1 + os->text_width(s), bottom + 7, 2, 12, PAL_SUN);
    if (!count && !length)
        os->text("Type, then press Enter.", MARGIN, 40, PAL_SOFT);
    if (menu) {
        os->fill(69, 55, 182, 132, PAL_SUN);            /* its outline */
        os->card(70, 56, 180, 130);
        for (i = 0; i < 6; i++) os->text(menu_items[i].label, 84, 68 + i * 19, PAL_INK);
    }
}

static void opened(void)
{
    second = alpha = locked = menu = false;
    top_from = -1;
}

static bool input(bool click)
{
    bool used = false;
    int i;
    (void)click;

    if (!menu && (os->hit(1, kb_Yequ) || (alpha && os->hit(3, kb_GraphVar)))) {
        fraction_key();
        alpha = locked;
        second = false;
        return true;
    }
    if (!menu && top_from >= 0 && (os->hit(7, kb_Down) || os->hit(7, kb_Right))) {
        fraction_key();
        return true;
    }
    if (os->hit(2, kb_Math) && !alpha) { menu = !menu; second = false; return true; }
    if (menu) {
        static const uint8_t where[6][2] = { { 3, 1 }, { 4, 1 }, { 5, 1 }, { 3, 2 }, { 4, 2 }, { 5, 2 } };
        for (i = 0; i < 6; i++)
            if (os->hit(where[i][0], (uint8_t)(1u << where[i][1]))) {
                add(menu_items[i].token);
                menu = false;
                return true;
            }
        return false;
    }

    if (os->hit(1, kb_2nd)) { second = !second; alpha = locked = false; used = true; }
    if (os->hit(2, kb_Alpha)) {
        locked = second;
        alpha = second || !alpha;
        second = false;
        used = true;
    }
    if (os->hit(1, kb_Del)) {
        if (top_from >= 0 && length == top_from) top_from = -1;
        else if (length) length--;
        used = true;
    }
    if (alpha) {
        for (i = 0; i < (int)(sizeof letters / sizeof *letters); i++)
            if (os->hit(letters[i].group, (uint8_t)(1u << letters[i].bit))) {
                add((uint8_t)letters[i].letter);
                alpha = locked;
                used = true;
            }
        for (i = 0; i < (int)(sizeof marks / sizeof *marks); i++)
            if (os->hit(marks[i].group, (uint8_t)(1u << marks[i].bit))) {
                add(marks[i].token);
                alpha = locked;
                used = true;
            }
    } else {
        for (i = 0; i < (int)(sizeof keymap / sizeof *keymap); i++)
            if (os->hit(keymap[i].group, (uint8_t)(1u << keymap[i].bit))) {
                uint8_t t = second ? keymap[i].shifted : keymap[i].plain;
                if (t) add(t);
                second = false;
                used = true;
            }
    }
    if (os->hit(6, kb_Enter)) {
        if (second && count) {                  /* 2nd Enter: the last line again, to edit */
            length = history[count - 1].length;
            for (i = 0; i < length; i++) line[i] = history[count - 1].tokens[i];
        } else {
            run();
        }
        second = false;
        top_from = -1;
        used = true;
    }
    return used;
}

static bool back(void)
{
    second = alpha = locked = false;
    if (menu) { menu = false; return true; }
    top_from = -1;
    if (length) length = 0;
    else if (count) count = 0;
    else return false;
    return true;
}

static const app_t calc = { "Calc", opened, draw, input, back, true, 0, 0 };

__attribute__((section(".entry"))) const app_t *plugin_main(const api_t *api)
{
    os = api;
    return &calc;
}
