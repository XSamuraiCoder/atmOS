#!/usr/bin/env python3
"""Writes src/asm/include/os_font.inc: the glyphs the TI-OS hooks draw with (osTheme.s).

Every glyph is 14 rows tall and takes 15 bytes: its advance, then the rows with the leftmost
pixel in bit 7 (pixels past the eighth are always background).

  osTheme_font   the size column of the menus, centred on the OS's own menu text.
                 Pixel Operator Bold, centred on that height. Space .. K, only what sizes use.
  osTheme_clock  '0' .. ':' for the status bar, Pixel Operator Bold (build/fonts).
  osTheme_icons  one per file type.
"""
import pathlib, re
from PIL import Image, ImageDraw, ImageFont

ROOT = pathlib.Path(__file__).resolve().parent.parent
HEIGHT = 14
ADVANCE = 10


def mirror(half):
    return half + half[::-1]


# 8 pixels wide with two pixel stems, to the same 10 rows as the other capitals
WIDE = {
    "M": ["##....##", "###..###", "########", "########", "##.##.##", "##.##.##", "##....##",
          "##....##", "##....##", "##....##"],
    "W": ["##....##", "##....##", "##....##", "##....##", "##.##.##", "##.##.##", "########",
          "########", "###..###", "##....##"],
    # the face's bold N is nearly its H: this one has the whole diagonal
    "N": ["##...##", "###..##", "###..##", "####.##", "##.#.##", "##.####", "##..###",
          "##..###", "##...##", "##...##"],
    "m": ["........", "........", "........", "########", "########", "##.##.##", "##.##.##",
          "##.##.##", "##.##.##", "##.##.##"],
    "w": ["........", "........", "........", "##....##", "##....##", "##.##.##", "##.##.##",
          "########", "########", "##....##"],
    # theta, which TI writes as "[" in program names: the face's zero would pass for it
    "[": ["..####..", ".##..##.", "##....##", "##....##", "##.##.##", "##.##.##", "##....##",
          "##....##", ".##..##.", "..####.."],
}


def size_glyphs():
    """The size column's characters: Pixel Operator Bold at its own size, so every pixel is as
    drawn, centred in the 14 rows of the OS's menu text. Returns {char: (advance, 14 rows)}.
    """
    font = ImageFont.truetype(str(ROOT / "build/fonts/PixelOperator-Bold.ttf"), 16)
    cells = {}
    for ch in ".0123456789?ABCDEFGHIJKLMNOPQRSTUVWXYZ[abcdefghijklmnopqrstuvwxyz":
        width = round(font.getlength(ch))
        image = Image.new("1", (16, 24))
        # TI writes theta as "[" in program names
        ImageDraw.Draw(image).text((0, 4), "0" if ch == "[" else ch, font=font, fill=1)
        if ch == "[":                                   # theta: a zero with a bar
            zero = [y for y in range(24) if any(image.getpixel((x, y)) for x in range(16))]
            ImageDraw.Draw(image).line((1, (zero[0] + zero[-1]) // 2, width - 2,
                                        (zero[0] + zero[-1]) // 2), fill=1)
        cells[ch] = width, ["".join("#" if image.getpixel((x, y)) else "." for x in range(width))
                            for y in range(24)]
    inked = [y for y, r in enumerate(cells["0"][1]) if "#" in r]
    top, cap = min(inked), max(inked) - min(inked) + 1
    above = (HEIGHT - cap - 1) // 2
    blank = "." * 8
    out = {}
    for ch, (width, rows) in cells.items():
        # the font's own bold, one pixel bigger each way: one straight row is doubled, and in the
        # wide characters one column where they are emptiest
        body = [r[:8].ljust(8, ".") for r in rows[top:top + cap]]
        below = [r[:8].ljust(8, ".") for r in rows[top + cap:top + cap + 2]]   # g p q y
        wide = [r for r in rows[top:top + cap + 3]]
        flat = [y for y in range(1, cap - 1) if body[y] in (body[y - 1], body[y + 1])]
        spare = [cap // 2]
        if ch.isalpha():        # an inked row, or a lowercase letter is left short (s was)
            flat = [y for y in flat if "#" in body[y]]
            spare = [y for y in range(1, cap - 1) if "#" in body[y]]
        again = min(flat or spare, key=lambda y: abs(y - cap // 2))
        body.insert(again, body[again])
        # never widened: doubling a column breaks diagonals (N came out as H). A character
        # whose ink is wider than the 8 pixels a row holds is drawn by hand instead
        if ch in WIDE:                          # also those the face draws unclearly
            width, body = len(WIDE[ch][0]) + 1, [r.ljust(8, ".") for r in WIDE[ch]]
        else:
            assert not any("#" in r[8:] for r in wide), ch
        if ch in WIDE:
            below = [blank] * 2
        room = HEIGHT - above - len(body) - len(below)
        out[ch] = width, [blank] * above + body + below + [blank] * room
    return out


ICONS = {   # name: (RGB, rows)
    "basic": ((0, 110, 230), ["######..", "#....##.", "#....###", "#......#", "#.####.#",
                              "#......#", "#.####.#", "#......#", "#.####.#", "#......#",
                              "#.###..#", "#......#", "#......#", "########"]),
    "asm":   ((230, 120, 0), mirror(["..#..#..", "..#..#..", ".######.", "########", "###..###",
                                     ".##..##.", "###..###"])),
    "c":     ((30, 160, 70), mirror(["..####..", ".######.", "###...##", "##...###", "##..####",
                                     "##..####", "##..####"])),
    "ice":   ((0, 160, 200), mirror(["...##...", ".#.##.#.", "..####..", "#..##..#", ".#.##.#.",
                                     "..####..", "########"])),
    "app":   ((150, 70, 220), mirror(["........", "###..###", "###..###", "###..###",
                                      "###..###", "........", "........"])),
}


FINANCE = ((30, 150, 70), [
    "................", "............###.", "............###.", "............###.",
    "........###.###.", "........###.###.", "........###.###.", "....###.###.###.",
    "....###.###.###.", "###.###.###.###.", "###.###.###.###.", "###.###.###.###.",
    "###.###.###.###.", "................", "################", "################"])


def status_figures():
    """'0' .. ':' from Pixel Operator Bold, the shell's face, on the status bar's 14 rows."""
    font = ImageFont.truetype(str(ROOT / "build/fonts/PixelOperator-Bold.ttf"), 16)
    out = {}
    for cp in range(ord("0"), ord(":") + 1):
        image = Image.new("1", (16, HEIGHT + 4))
        ImageDraw.Draw(image).text((0, 0), chr(cp), font=font, fill=1)
        rows = ["".join("#" if image.getpixel((x, y)) else " " for x in range(16))
                for y in range(2, HEIGHT + 2)]
        out[cp] = (0, rows)
    return out


def encode(advance, rows):
    assert len(rows) == HEIGHT, rows
    assert not any(c == "#" for r in rows for c in r[8:]), rows
    return [advance] + [sum(0x80 >> i for i, c in enumerate(r[:8]) if c == "#") for r in rows]


def db(values):
    return "\tdb\t" + ", ".join(f"${v:02X}" for v in values)


def main():
    blank = ["........"] * HEIGHT
    status = status_figures()
    head = "; generated by build/gen_os_font.py - do not edit"
    lines = [head, "osTheme_font:"]
    big = size_glyphs()
    lines += [db(encode(*big.get(chr(cp), (6, blank)))) for cp in range(ord(" "), ord("z") + 1)]
    clock = [head, "osTheme_clockFont:"]
    for cp in range(ord("0"), ord(":") + 1):        # set tight: one blank column after the ink
        width, rows = status[cp]
        rows = [r.replace("#", "#")[:8].ljust(8) for r in rows]
        left = min(r.index("#") for r in rows if "#" in r)
        right = max(r.rindex("#") for r in rows if "#" in r)
        clock.append(db(encode(right - left + 2, [r[left:].ljust(8) for r in rows])))
    MENU_BG = [0xC7, 0x18]          # plugins/menus/rows.s: osMenu_bg
    # type icons as 16 x 16 pictures of 0 (background) and 1, drawn by the same code as real icons
    lines += ["osTheme_icons:"]
    for _, rows in ICONS.values():
        wide = ["".join(c * 2 for c in r) for r in rows]
        square = ["." * 16] + wide + ["." * 16] * (15 - len(wide))
        for r in square:
            lines.append(db([int(c == "#") for c in r]))
    lines += [db([int(c == "#") for c in r]) for r in FINANCE[1]]     # kind 6
    lines += [db([int(6 <= x <= 9 and 2 <= y <= 13 or 6 <= y <= 9 and 2 <= x <= 13)
                  for x in range(16)]) for y in range(16)]              # kind 7: Create New
    lines += ["osTheme_iconColors:\t\t; the background, then the icon's color, both 565"]
    for (r, g, b), _ in [*ICONS.values(), FINANCE, ((0, 110, 230), None)]:
        v = (r >> 3) << 11 | (g >> 2) << 5 | b >> 3
        lines.append(db([*MENU_BG, v & 255, v >> 8]))
    # the colors of program and app icons, taken from the shell's own tables (files.c)
    files = (ROOT / "build/icon_colors.c").read_text()
    ti = [int(v) for v in re.findall(r"\d+", re.search(
        r"ti_icon_color_map\[256\] = \{(.*?)\};", files, re.S).group(1))]
    dcs = [tuple(map(int, m)) for m in re.findall(r"\{\s*(\d+),\s*(\d+),\s*(\d+)\s*\}",
           re.search(r"program_icon_colors\[.*?= \{(.*?)\};", files, re.S).group(1))]
    assert len(ti) == 256 and len(dcs) == 24

    def color(r, g_, b):
        v = (r >> 3) << 11 | (g_ >> 2) << 5 | b >> 3
        return [v & 255, v >> 8]

    cube = [(n // 36 * 51, n // 6 % 6 * 51, n % 6 * 51) for n in range(216)]
    lines += ["osTheme_tiColors:\t\t; icon byte -> 565"]
    for i in range(0, 256, 8):
        lines.append(db(sum((color(*cube[v - 30]) for v in ti[i:i + 8]), [])))
    lines += ["osTheme_dcsColors:\t\t; DCS digit '0' .. 'H' -> 565; see color_icon_pixel"]
    out = []
    for ch in range(ord("0"), ord("H") + 1):
        c = ch - 48 if ch <= 57 else ch - 65 + 17 if ch >= 65 else -1
        clear = c <= 0 or 10 <= c <= 16 or c in (18, 23)
        out += MENU_BG if clear else color(*dcs[c - 1])
    lines.append(db(out))
    (ROOT / "src/asm/include/clock_font.inc").write_text("\n".join(clock) + "\n")
    (ROOT / "plugins/menus/art.inc").write_text("\n".join(lines) + "\n")


if __name__ == "__main__":
    main()
