#!/usr/bin/env python3
"""Builds the TRE logo files from the hero render (render_hero.py) plus the wordmark.

  tre_large-logo.png      512x512 opaque tile (CfgMods picture, launcher)
  tre_logo_medium_ca.png  512x512 tile with rounded corners (mod.cpp picture/logo)
  tre-small-logo.png      256x256 tile with rounded corners (README)
  tre_radio_logo.png      128x128 black pixel-LCD TRE on transparent (PRC-117F / PRC-152 display)

Usage: python tools/logo/compose.py <hero render png> <output dir>      (needs Pillow)
"""
import os
import sys

from PIL import Image, ImageDraw, ImageFilter, ImageFont

sys.path.insert(0, os.path.dirname(__file__))
from prepare_prc152 import GLYPHS  # noqa: E402  same pixel font as the radio's LCD

WHITE = (246, 242, 230, 255)
AMBER = (242, 176, 36, 255)


def font(size):
    for name in ("bahnschrift.ttf", "arialnb.ttf", "DejaVuSans-Bold.ttf"):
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


def tile(hero):
    """Hero render with the wordmark on the dark left side; size follows the render."""
    size = hero.width
    k = size / 1024
    image = hero.convert("RGBA")
    text = Image.new("RGBA", image.size, (0, 0, 0, 0))
    d = ImageDraw.Draw(text)
    x = 70 * k
    d.text((x, 330 * k), "TRE", font=font(int(330 * k)), fill=WHITE, anchor="ls")
    d.rectangle((x + 6 * k, 370 * k, x + 340 * k, 382 * k), fill=AMBER)
    sub = font(int(54 * k))
    for i, line in enumerate(("TACTICAL", "RADIO", "ENVIRONMENT")):
        d.text((x + 4 * k, (450 + i * 58) * k), line, font=sub, fill=WHITE, anchor="ls")
    shadow = Image.new("RGBA", image.size, (0, 0, 0, 0))
    shadow.putalpha(text.getchannel("A").filter(ImageFilter.GaussianBlur(10 * k)).point(lambda v: int(v * 0.7)))
    image.alpha_composite(shadow)
    image.alpha_composite(text)
    return image


def rounded(image, radius):
    mask = Image.new("L", image.size, 0)
    ImageDraw.Draw(mask).rounded_rectangle((0, 0, image.width - 1, image.height - 1), radius=radius, fill=255)
    out = image.copy()
    out.putalpha(mask)
    return out


def radio_wordmark():
    """TRE in the 5x7 LCD pixel font, black on transparent, 128x128 (the dialogs tint it)."""
    cell, gap = 6, 1
    width = 3 * (5 + gap) * cell - gap * cell
    image = Image.new("RGBA", (128, 128), (0, 0, 0, 0))
    d = ImageDraw.Draw(image)
    x, y = (128 - width) // 2, (128 - 7 * cell) // 2
    for ch in "TRE":
        for row, bits in enumerate(GLYPHS[ch]):
            for col, bit in enumerate(bits):
                if bit == "1":
                    px, py = x + col * cell, y + row * cell
                    d.rectangle((px, py, px + cell - 2, py + cell - 2), fill=(0, 0, 0, 255))
        x += (5 + gap) * cell
    return image


def main():
    if len(sys.argv) != 3:
        print(__doc__)
        return 2
    hero = Image.open(sys.argv[1])
    out = sys.argv[2]
    os.makedirs(out, exist_ok=True)
    big = tile(hero)
    t512 = big.resize((512, 512), Image.LANCZOS)
    t512.convert("RGB").convert("RGBA").save(os.path.join(out, "tre_large-logo.png"))
    rounded(t512, 40).save(os.path.join(out, "tre_logo_medium_ca.png"))
    rounded(big.resize((256, 256), Image.LANCZOS), 20).save(os.path.join(out, "tre-small-logo.png"))
    radio_wordmark().save(os.path.join(out, "tre_radio_logo.png"))
    print("written to", out)
    return 0


if __name__ == "__main__":
    sys.exit(main())
