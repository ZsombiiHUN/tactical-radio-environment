#!/usr/bin/env python3
"""Draws the VIC-3 FFCS intercom panel and its knob overlays (TRE's own artwork, GPLv3 like the rest of TRE).

The panel is one 2048x2048 image; every knob state is a transparent 2048x2048 overlay with only that knob,
drawn on top of the panel by the dialog. Knob centers match the click areas in vic3_ffcs_intercomDialog.hpp.

Usage: python tools/vic3_art.py <output dir>      (needs Pillow)
Then convert to PAA, for example: hemtt utils paa convert <png> <paa>
"""
import math
import os
import sys

from PIL import Image, ImageDraw, ImageFont

SIZE = 2048
CENTERS = {  # knob centers in the 2048 canvas, measured from the click areas of the dialog
    "work": (842, 1012),
    "monitor": (1234, 1018),
    "volume": (848, 1314),
    "intercom": (1216, 1326),
}
KNOB_R = 78
LABEL_R = 128

# Pointer angle per state, degrees clockwise from straight up, and the label printed at that angle
STATES = {
    "work": [(-120 + 30 * i, label) for i, label in enumerate(["INT", "A", "B", "C", "D", "E", "F"])],
    "monitor": [(-120 + 30 * i, label) for i, label in enumerate(["WK", "A", "B", "C", "D", "E", "F", "ALL"])],
    "intercom": [(-135 + 30 * i, label) for i, label in enumerate(["PTT", "LIVE", "VOX", "O/R"])],
    "volume": [(-150 + 30 * i, None) for i in range(11)],
}
CAPTIONS = {"work": "WORK", "monitor": "MONITOR", "volume": "VOLUME", "intercom": "INTERCOM"}

HOUSING = (66, 74, 58, 255)
HOUSING_EDGE = (40, 45, 35, 255)
FACE = (18, 19, 18, 255)
TEXT = (232, 232, 222, 255)
KNOB = (58, 60, 58, 255)
KNOB_EDGE = (28, 29, 28, 255)
POINTER = (240, 240, 232, 255)


def font(size):
    for name in ("arialbd.ttf", "DejaVuSans-Bold.ttf", "LiberationSans-Bold.ttf"):
        for folder in ("C:/Windows/Fonts", "/usr/share/fonts/truetype/dejavu", "/usr/share/fonts/truetype/liberation"):
            path = os.path.join(folder, name)
            if os.path.exists(path):
                return ImageFont.truetype(path, size)
    return ImageFont.load_default()


def polar(center, radius, angle):
    rad = math.radians(angle)
    return center[0] + radius * math.sin(rad), center[1] - radius * math.cos(rad)


def text_centered(draw, xy, text, size):
    f = font(size)
    left, top, right, bottom = draw.textbbox((0, 0), text, font=f)
    draw.text((xy[0] - (right - left) / 2 - left, xy[1] - (bottom - top) / 2 - top), text, font=f, fill=TEXT)


def bolt(draw, center, r=22):
    x, y = center
    draw.ellipse((x - r, y - r, x + r, y + r), fill=(92, 96, 88, 255), outline=HOUSING_EDGE, width=4)
    draw.line((x - r * 0.6, y, x + r * 0.6, y), fill=HOUSING_EDGE, width=5)


def panel():
    image = Image.new("RGBA", (SIZE, SIZE), (0, 0, 0, 0))
    d = ImageDraw.Draw(image)
    # cables leaving the bottom of the box
    for x in (860, 1180):
        d.rounded_rectangle((x - 34, 1540, x + 34, 2048), radius=30, fill=(54, 58, 44, 255), outline=HOUSING_EDGE, width=4)
        for y in range(1600, 2048, 60):
            d.line((x - 30, y, x + 30, y + 18), fill=(40, 44, 34, 255), width=6)
        d.rectangle((x - 52, 1540, x + 52, 1610), fill=(30, 31, 30, 255), outline=HOUSING_EDGE, width=4)
    # mounting ears
    for x0, x1 in ((470, 600), (1440, 1570)):
        d.rounded_rectangle((x0, 1050, x1, 1270), radius=26, fill=HOUSING, outline=HOUSING_EDGE, width=6)
        bolt(d, ((x0 + x1) / 2, 1110))
        bolt(d, ((x0 + x1) / 2, 1210))
    # housing and face plate
    d.rounded_rectangle((570, 760, 1470, 1560), radius=60, fill=HOUSING, outline=HOUSING_EDGE, width=10)
    d.rounded_rectangle((620, 810, 1420, 1510), radius=28, fill=FACE, outline=(8, 8, 8, 255), width=6)
    for corner in ((600, 790), (1440, 790), (600, 1530), (1440, 1530)):
        bolt(d, corner, 16)
    text_centered(d, (1020, 1480), "VIC-3 FFCS", 26)
    # scales and captions
    for name, center in CENTERS.items():
        if name == "volume":
            arc_box = (center[0] - LABEL_R + 10, center[1] - LABEL_R + 10, center[0] + LABEL_R - 10, center[1] + LABEL_R - 10)
            # PIL measures arcs from 3 o'clock; ours start at 12 o'clock
            for start, end, colour in ((-150, 60, (70, 190, 80, 255)), (60, 105, (235, 210, 60, 255)), (105, 150, (215, 50, 40, 255))):
                d.arc(arc_box, start - 90, end - 90, fill=colour, width=16)
        else:
            for angle, label in STATES[name]:
                text_centered(d, polar(center, LABEL_R, angle), label, 30)
                tick_in, tick_out = polar(center, KNOB_R + 8, angle), polar(center, KNOB_R + 22, angle)
                d.line((tick_in, tick_out), fill=TEXT, width=4)
        text_centered(d, (center[0], center[1] + KNOB_R + 62 if name in ("volume", "intercom") else center[1] + KNOB_R + 50),
                      CAPTIONS[name], 34)
    return image


def knob(name, angle):
    image = Image.new("RGBA", (SIZE, SIZE), (0, 0, 0, 0))
    d = ImageDraw.Draw(image)
    cx, cy = CENTERS[name]
    # knurled rim
    teeth = 36
    rim = [polar((cx, cy), KNOB_R + (6 if i % 2 else 0), i * 360 / (teeth * 2)) for i in range(teeth * 2)]
    d.polygon(rim, fill=KNOB_EDGE)
    d.ellipse((cx - KNOB_R, cy - KNOB_R, cx + KNOB_R, cy + KNOB_R), fill=KNOB, outline=KNOB_EDGE, width=6)
    d.ellipse((cx - KNOB_R * 0.55, cy - KNOB_R * 0.55, cx + KNOB_R * 0.55, cy + KNOB_R * 0.55), fill=(72, 74, 72, 255))
    # pointer bar across the knob, white end marks the position
    tail, tip = polar((cx, cy), KNOB_R * 0.75, angle + 180), polar((cx, cy), KNOB_R * 0.95, angle)
    d.line((tail, tip), fill=(34, 35, 34, 255), width=30)
    d.line((polar((cx, cy), KNOB_R * 0.25, angle), tip), fill=POINTER, width=18)
    d.ellipse((cx - 12, cy - 12, cx + 12, cy + 12), fill=(30, 30, 30, 255))
    return image


def main():
    if len(sys.argv) != 2:
        print(__doc__)
        return 2
    out = sys.argv[1]
    os.makedirs(os.path.join(out, "ui"), exist_ok=True)
    panel().save(os.path.join(out, "ui", "vic3_ffcs.png"))
    for name, states in STATES.items():
        os.makedirs(os.path.join(out, "knobs", name), exist_ok=True)
        for index, (angle, _) in enumerate(states):
            knob(name, angle).save(os.path.join(out, "knobs", name, f"{name}_{index}.png"))
    print("written to", out)
    return 0


if __name__ == "__main__":
    sys.exit(main())
