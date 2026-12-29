#!/usr/bin/env python3
"""Writes icon.png, atmOS's 16 x 16 Flash App icon: sunrise over the edge of a planet."""
import pathlib
from PIL import Image

SKY = [(0, 0, 85), (36, 0, 85), (36, 36, 170), (73, 36, 170), (109, 36, 170), (146, 36, 170),
       (182, 73, 170), (219, 73, 85), (255, 109, 85), (255, 146, 85), (255, 182, 85)]


def main():
    icon = Image.new("RGB", (16, 16), (255, 255, 255))
    for y in range(16):
        for x in range(16):
            corner = min(x, 15 - x) + min(y, 15 - y)
            if corner < 2:                          # rounded corners, on the menu's white
                continue
            color = SKY[min(y, len(SKY) - 1)]
            if (x - 7.5) ** 2 + (y - 10) ** 2 <= 14:
                color = (255, 255, 170) if (x - 7.5) ** 2 + (y - 10) ** 2 <= 8 else (255, 219, 85)
            d = (x - 7.5) ** 2 + (y - 27) ** 2      # the planet, well below the frame
            if d <= 16.6 ** 2:
                color = (0, 0, 0) if d <= 15.6 ** 2 else (255, 255, 255)
            icon.putpixel((x, y), color)
    icon.save(pathlib.Path(__file__).resolve().parent.parent / "icon.png")


if __name__ == "__main__":
    main()
