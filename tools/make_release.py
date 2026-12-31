#!/usr/bin/env python3
"""Writes bin/atmOS2.zip from a finished build ("make release")."""
import pathlib, zipfile

ROOT = pathlib.Path(__file__).resolve().parent.parent
THEMES = ("SUNSET", "OCEAN", "FOREST")
FONTS = ("SANSERIF", "FREDOKA", "GROTESK", "BUNGEE")


def files():
    for name in ("readme.txt", "LICENSE", "THIRD_PARTY_NOTICES.txt"):
        yield name, ROOT / name
    for path in [ROOT / "bin/clibs.8xg", ROOT / "bin/ATMOS.8xp", *ROOT.glob("bin/atmOS.*.8xv")]:
        yield f"install/{path.name}", path
    yield "plugins/apps/CALC.8xv", ROOT / "bin/plugins/CALC.8xv"
    for name in THEMES:
        yield f"plugins/themes/{name}.8xv", ROOT / f"bin/plugins/{name}.8xv"
    for name in FONTS:
        yield f"plugins/fonts/{name}.8xv", ROOT / f"plugins/fonts/{name}.8xv"
        yield f"plugins/fonts/{name}-OFL.txt", ROOT / f"plugins/fonts/{name}-OFL.txt"


def main():
    out = ROOT / "bin/atmOS2.zip"
    with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED) as z:
        for name, path in files():
            z.write(path, f"atmOS2/{name}")
    print(out.relative_to(ROOT))


if __name__ == "__main__":
    main()
