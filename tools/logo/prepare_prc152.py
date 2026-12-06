#!/usr/bin/env python3
"""Prepares the PRC-152 texture for the logo render: paints out the maker's trademarks and puts TRE on the LCD.

The in-game texture is not changed; this writes a copy.

Usage: python tools/logo/prepare_prc152.py <prc-152.png from mlod2obj> <out png>
"""
import sys

from PIL import Image, ImageDraw

# Regions in the 2048 texture holding the maker's name and model badge (front view big + small).
TRADEMARKS = [(1309, 318, 1638, 419), (429, 947, 589, 997), (1516, 1781, 1754, 1840), (528, 1627, 647, 1656)]
LCD = (1362, 980, 1913, 1126)  # inside of the big front display
LCD_SMALL = (450, 1252, 718, 1328)  # small front view display (has its own status text)
INK = (24, 40, 26)
GLASS = (150, 196, 152)

# 5x7 pixel font, only the glyphs we use
GLYPHS = {
    "T": ["11111", "00100", "00100", "00100", "00100", "00100", "00100"],
    "R": ["11110", "10001", "10001", "11110", "10100", "10010", "10001"],
    "E": ["11111", "10000", "10000", "11110", "10000", "10000", "11111"],
    "C": ["01110", "10001", "10000", "10000", "10000", "10001", "01110"],
    "H": ["10001", "10001", "10001", "11111", "10001", "10001", "10001"],
    "0": ["01110", "10011", "10101", "10101", "11001", "10001", "01110"],
    "1": ["00100", "01100", "00100", "00100", "00100", "00100", "01110"],
    "S": ["01111", "10000", "10000", "01110", "00001", "00001", "11110"],
    "A": ["01110", "10001", "10001", "11111", "10001", "10001", "10001"],
    "N": ["10001", "11001", "10101", "10011", "10001", "10001", "10001"],
    "Y": ["10001", "10001", "01010", "00100", "00100", "00100", "00100"],
    " ": ["00000"] * 7,
}


def pixel_text(draw, x, y, text, cell, gap=1):
    """Draws text from GLYPHS; cell = size of one LCD pixel; returns the width used."""
    for ch in text:
        for row, bits in enumerate(GLYPHS[ch]):
            for col, bit in enumerate(bits):
                if bit == "1":
                    px, py = x + col * cell, y + row * cell
                    draw.rectangle((px, py, px + cell - 2, py + cell - 2), fill=INK)
        x += (5 + gap) * cell
    return x


def text_width(text, cell, gap=1):
    return len(text) * (5 + gap) * cell - gap * cell


def main():
    if len(sys.argv) != 3:
        print(__doc__)
        return 2
    im = Image.open(sys.argv[1]).convert("RGB")
    d = ImageDraw.Draw(im)
    for box in TRADEMARKS:
        sample = im.getpixel((box[0] - 12, (box[1] + box[3]) // 2))
        d.rectangle(box, fill=sample)

    x0, y0, x1, y1 = LCD
    d.rectangle((x0 + 8, y0 + 8, x1 - 8, y1 - 8), fill=GLASS)
    big = 12
    pixel_text(d, (x0 + x1) // 2 - text_width("TRE", big) // 2, y0 + 14, "TRE", big)
    small = 5
    pixel_text(d, x0 + 22, y1 - 7 * small - 14, "CH 01", small)
    # signal-strength bars at the right of the bottom row
    for i in range(5):
        h = (i + 1) * small * 1.4
        bx = x1 - 22 - (5 - i) * small * 2.2
        d.rectangle((bx, y1 - 14 - h, bx + small * 1.5, y1 - 14), fill=INK)

    x0, y0, x1, y1 = LCD_SMALL
    d.rectangle((x0, y0, x1, y1), fill=GLASS)
    pixel_text(d, (x0 + x1) // 2 - text_width("TRE", 7) // 2, y0 + 14, "TRE", 7)

    im.save(sys.argv[2])
    return 0


if __name__ == "__main__":
    sys.exit(main())
