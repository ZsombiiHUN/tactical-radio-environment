#!/usr/bin/env python3
"""Draws the TRE logos (TRE's own artwork, GPLv3 like the rest of TRE).

  tre_large-logo.png      512x512 opaque tile (CfgMods picture, launcher)
  tre_logo_medium_ca.png  512x512 transparent badge (mod.cpp picture/logo)
  tre_radio_logo.png      128x128 black wordmark on transparent (PRC-117F / PRC-152 display)
  tre-small-logo.png      256x256 transparent badge (README)

Usage: python tools/logo_art.py <output dir>      (needs Pillow)
Then convert to PAA, for example: hemtt utils paa convert <png> <paa>
"""
import math
import os
import sys

from PIL import Image, ImageDraw, ImageFilter, ImageFont

OLIVE_DARK = (34, 40, 28, 255)
OLIVE = (78, 92, 58, 255)
SAND = (226, 208, 150, 255)
SIGNAL = (240, 186, 60, 255)
WHITE = (244, 242, 232, 255)


def font(size, condensed=True):
    names = ("bahnschrift.ttf", "arialbd.ttf", "DejaVuSans-Bold.ttf") if condensed else ("arialbd.ttf", "DejaVuSans-Bold.ttf")
    for name in names:
        for folder in ("C:/Windows/Fonts", "/usr/share/fonts/truetype/dejavu"):
            path = os.path.join(folder, name)
            if os.path.exists(path):
                f = ImageFont.truetype(path, size)
                if name == "bahnschrift.ttf":
                    try:
                        f.set_variation_by_name("Bold Condensed")
                    except (OSError, ValueError):
                        pass
                return f
    return ImageFont.load_default()


def centered_text(draw, center, text, f, fill):
    left, top, right, bottom = draw.textbbox((0, 0), text, font=f)
    draw.text((center[0] - (right - left) / 2 - left, center[1] - (bottom - top) / 2 - top), text, font=f, fill=fill)


def emblem(size, background):
    """Antenna mast with signal arcs above the TRE wordmark."""
    scale = size / 512
    image = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    d = ImageDraw.Draw(image)
    if background:
        d.rectangle((0, 0, size, size), fill=OLIVE_DARK)
        # subtle diagonal stripes
        for x in range(-size, size * 2, int(28 * scale)):
            d.line((x, 0, x + size, size), fill=(40, 47, 33, 255), width=max(1, int(8 * scale)))
        d.rectangle((int(10 * scale), int(10 * scale), size - int(10 * scale), size - int(10 * scale)), outline=OLIVE, width=max(2, int(8 * scale)))
    else:
        r = size / 2 - 6 * scale
        d.ellipse((size / 2 - r, size / 2 - r, size / 2 + r, size / 2 + r), fill=OLIVE_DARK, outline=SAND, width=max(2, int(10 * scale)))

    mast_x, mast_top, mast_bottom = size / 2, 120 * scale, 255 * scale
    # signal arcs either side of the mast tip
    for i, radius in enumerate((46, 82, 118)):
        rr = radius * scale
        box = (mast_x - rr, mast_top - rr, mast_x + rr, mast_top + rr)
        width = max(2, int((14 - 2 * i) * scale))
        colour = SIGNAL if i < 2 else SAND
        d.arc(box, 200, 250, fill=colour, width=width)
        d.arc(box, 290, 340, fill=colour, width=width)
    # mast and tip
    d.line((mast_x, mast_top, mast_x, mast_bottom), fill=WHITE, width=max(2, int(12 * scale)))
    d.ellipse((mast_x - 14 * scale, mast_top - 14 * scale, mast_x + 14 * scale, mast_top + 14 * scale), fill=SIGNAL)
    d.polygon([(mast_x - 46 * scale, mast_bottom + 6 * scale), (mast_x + 46 * scale, mast_bottom + 6 * scale), (mast_x, mast_bottom - 36 * scale)], fill=WHITE)

    centered_text(d, (size / 2, 340 * scale), "TRE", font(int(150 * scale)), WHITE)
    centered_text(d, (size / 2, 430 * scale), "TACTICAL RADIO", font(int(38 * scale)), SAND)
    centered_text(d, (size / 2, 470 * scale), "ENVIRONMENT", font(int(38 * scale)), SAND)
    return image


def radio_wordmark():
    """Black slanted TRE, like a manufacturer mark on the radio display."""
    big = Image.new("RGBA", (512, 512), (0, 0, 0, 0))
    d = ImageDraw.Draw(big)
    centered_text(d, (256, 256), "TRE", font(190), (0, 0, 0, 255))
    big = big.transform(big.size, Image.AFFINE, (1, 0.25, -64, 0, 1, 0), resample=Image.BICUBIC)
    d = ImageDraw.Draw(big)
    d.line((70, 360, 440, 360), fill=(0, 0, 0, 255), width=14)
    return big.resize((128, 128), Image.LANCZOS)


def main():
    if len(sys.argv) != 2:
        print(__doc__)
        return 2
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    emblem(512, background=True).convert("RGB").convert("RGBA").save(os.path.join(out, "tre_large-logo.png"))
    emblem(512, background=False).save(os.path.join(out, "tre_logo_medium_ca.png"))
    emblem(256, background=False).save(os.path.join(out, "tre-small-logo.png"))
    radio_wordmark().save(os.path.join(out, "tre_radio_logo.png"))
    print("written to", out)
    return 0


if __name__ == "__main__":
    sys.exit(main())
