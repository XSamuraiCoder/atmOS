#!/usr/bin/env python3
"""Writes src/font.inc, the shell's face, from Pixel Operator (CC0, tools/fonts).

Pixel Operator is drawn on a 16 px grid, so at that size its pixels come out exactly as
designed. Needs Pillow, and CEdev's convfont on PATH.
"""
import pathlib, subprocess, tempfile
from PIL import Image, ImageDraw, ImageFont

ROOT = pathlib.Path(__file__).resolve().parent.parent
CODES = list(range(32, 127)) + list(range(160, 256))
# two characters the calculator needs and the face lacks, drawn here: {code: (width, rows)}
DRAWN = {
    127: (8, ["  ###  ", " #   # ", "#     #", "#     #", "#######", "#     #", "#     #",
              " #   # ", "  ###  "]),                                     # theta
    129: (7, ["      ", "     #", "    # ", "    # ", "   #  ", "  #   ", "  #   ", " #    ",
              "##### "]),                                                  # fraction bar
}


def render():
    """{code: (width, rows)} with all glyphs cut to the same rows."""
    font = ImageFont.truetype(str(ROOT / "tools/fonts/PixelOperator.ttf"), 16)
    cells = {}
    for cp in range(32, 256):
        ch = chr(cp) if cp in CODES else " "
        width = max(1, round(font.getlength(ch)))
        image = Image.new("1", (width + 4, 24))
        ImageDraw.Draw(image).text((0, 4), ch, font=font, fill=1)
        cells[cp] = width, [[image.getpixel((x, y)) for x in range(width)] for y in range(24)]
    # the rows that ASCII uses; accents that reach higher are cut
    used = [y for cp in range(33, 127) for y, r in enumerate(cells[cp][1]) if any(r)]
    top, bottom = min(used), max(used) + 1
    out = {cp: (w, ["".join("#" if p else " " for p in r) for r in rows[top:bottom]])
           for cp, (w, rows) in cells.items()}
    baseline = max(y for y, r in enumerate(out[65][1]) if "#" in r) + 1
    for cp, (width, art) in DRAWN.items():          # stood on the baseline, as capitals are
        rows = [" " * width] * (bottom - top)
        rows[baseline - len(art):baseline] = [r.ljust(width)[:width] for r in art]
        out[cp] = width, rows
    return out


def main():
    glyphs = render()
    height = len(glyphs[65][1])
    text = ["convfont", ": Font Metadata", ": Font Properties", f"Height: {height}",
            "Double width: True", "Code page: Win-1252", ": Font Metrics", "Weight: Normal",
            "Style: Sans-serif", "Style: Upright", "Style: Proportional", "Italic adjust: 0",
            "Space above: 0", "Space below: 0", "Cap height: 2", "x-height: 4",
            f"Baseline: {height - 3}", "Font Data:"]
    for cp in range(0, 256):
        width, rows = glyphs.get(cp, (glyphs[32][0], glyphs[32][1]))
        text += [f"Code point: {cp}", f"Width: {width}", "Data:"]
        text += ["".join(c * 2 for c in r) for r in rows]
    with tempfile.TemporaryDirectory() as tmp:
        source = pathlib.Path(tmp) / "ui.convfont"
        source.write_text("\n".join(text) + "\n")
        subprocess.run(["convfont", "-o", "carray", "-t", str(source),
                        str(ROOT / "src/font.inc")], check=True)
    print("font.inc:", height, "rows")


if __name__ == "__main__":
    main()
