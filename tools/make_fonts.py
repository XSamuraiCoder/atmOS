#!/usr/bin/env python3
"""Writes plugins/fonts/*.8xv, the fonts atmOS 1 came with, as fontlibc font packs.

Downloads them from Google Fonts (SIL OFL 1.1, the licenses are kept beside them), fixes each at
Regular weight, and has cefont make 12 px packs with hinted FreeType. Needs
"pip install cefont fonttools".
"""
import pathlib, subprocess, tempfile, urllib.request
from fontTools.ttLib import TTFont
from fontTools.varLib import instancer

OUT = pathlib.Path(__file__).resolve().parent.parent / "plugins/fonts"
BASE = "https://raw.githubusercontent.com/google/fonts/main/ofl/"
FONTS = {  # appvar: (folder, file)
    "SANSERIF": ("opensans", "OpenSans%5Bwdth%2Cwght%5D.ttf"),
    "FREDOKA": ("fredoka", "Fredoka%5Bwdth%2Cwght%5D.ttf"),
    "GROTESK": ("spacegrotesk", "SpaceGrotesk%5Bwght%5D.ttf"),
    "BUNGEE": ("bungee", "Bungee-Regular.ttf"),
}


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        for name, (folder, file) in FONTS.items():
            ttf = pathlib.Path(tmp) / f"{name}.ttf"
            urllib.request.urlretrieve(f"{BASE}{folder}/{file}", ttf)
            urllib.request.urlretrieve(f"{BASE}{folder}/OFL.txt", OUT / f"{name}-OFL.txt")
            font = TTFont(ttf)
            if "fvar" in font:          # a variable font's default need not be Regular
                axes = {a.axisTag: 400 if a.axisTag == "wght" else a.defaultValue
                        for a in font["fvar"].axes}
                instancer.instantiateVariableFont(font, axes).save(ttf)
            subprocess.run(["cefont", "build", str(ttf), "--name", name, "-s", "12",
                            "--engine", "freetype", "-o", str(OUT / f"{name}.8xv")], check=True)


if __name__ == "__main__":
    main()
