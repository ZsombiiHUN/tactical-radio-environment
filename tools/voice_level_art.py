#!/usr/bin/env python3
"""Builds the voice level HUD textures in addons/sys_gui/data/ui.

voice_level_ca.paa       64x64 white icon, tinted in game. Material Symbols "record_voice_over"
                         (rounded, filled), Apache License 2.0, Google.
voice_level_preview.paa  256x64 preview for the layout editor (Options > Game > Layout).

Needs Pillow, ImageMagick (`magick`, renders the SVG) and HEMTT (`hemtt utils paa convert`).
The preview text uses Roboto Condensed (OFL), the font Arma's HUD uses:

    python tools/voice_level_art.py --font path/to/RobotoCondensed[wght].ttf
"""

import argparse
import subprocess
import tempfile
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "addons" / "sys_gui" / "data" / "ui"

# Material Symbols Rounded, record_voice_over, FILL 1, 24 px grid (viewBox 0 -960 960 960)
ICON_PATH = (
    "M920-600q0 69-24.5 131.5T829-355q-12 14-30 15t-32-13q-13-13-12-31t12-33q30-38 46.5-85t16.5-98"
    "q0-51-16.5-97T767-781q-12-15-12.5-33t12.5-32q13-14 31.5-13.5T829-845q42 51 66.5 113.5T920-600Z"
    "m-182 0q0 32-10 61.5T700-484q-11 15-29.5 15.5T638-482q-13-13-13.5-31.5T633-549q6-11 9.5-24t3.5-27"
    "q0-14-3.5-27t-9.5-25q-9-17-8.5-35t13.5-31q14-14 32.5-13.5T700-716q18 25 28 54.5t10 61.5Z"
    "M360-440q-66 0-113-47t-47-113q0-66 47-113t113-47q66 0 113 47t47 113q0 66-47 113t-113 47Z"
    "M40-200v-32q0-33 17-62t47-44q51-26 115-44t141-18q77 0 141 18t115 44q30 15 47 44t17 62v32"
    "q0 33-23.5 56.5T600-120H120q-33 0-56.5-23.5T40-200Z"
)

# Default colour scale (yellow - orange - red), as in sys_gui/script_component.hpp
COLORS = [(255, 255, 0), (255, 212, 0), (255, 166, 0), (255, 112, 0), (255, 0, 0)]


def render_icon(size: int, tmp: Path) -> Image.Image:
    svg = tmp / "icon.svg"
    png = tmp / f"icon_{size}.png"
    svg.write_text(
        '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 -960 960 960" '
        f'width="{size}" height="{size}"><path fill="#fff" d="{ICON_PATH}"/></svg>'
    )
    subprocess.run(["magick", "-background", "none", str(svg), str(png)], check=True)
    return Image.open(png).convert("RGBA")


def to_paa(image: Image.Image, target: Path, tmp: Path) -> None:
    png = tmp / (target.stem + ".png")
    image.save(png)
    target.unlink(missing_ok=True)  # hemtt refuses to overwrite
    subprocess.run(["hemtt", "utils", "paa", "convert", str(png), str(target)], check=True)
    print(target.relative_to(ROOT))


def render_preview(icon: Image.Image, font_path: str) -> Image.Image:
    # Same layout as fnc_showVoiceLevel in design units
    # (236 x 52 px at 1080p, 5.45 x 1.2 GUI grid cells), fitted into the 256 x 64 power-of-two texture
    w, h, k = 256, 64, 256 / 236
    oy = (h - 52 * k) / 2
    image = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    draw = ImageDraw.Draw(image)
    draw.rectangle([0, oy, w - 1, oy + 52 * k], fill=(0, 0, 0, 128))
    image.alpha_composite(icon.resize((round(40 * k),) * 2, Image.LANCZOS), (round(12 * k), round(oy + 6 * k)))
    level = 2
    for i in range(5):
        bar_h = 26 * (0.36 + 0.16 * i) * k
        x = (62 + i * 10) * k
        colour = COLORS[level] + (240,) if i <= level else (255, 255, 255, 55)
        draw.rectangle([x, oy + 39 * k - bar_h, x + 7 * k - 1, oy + 39 * k - 1], fill=colour)
    font = ImageFont.truetype(font_path, round(25 * k))
    try:
        font.set_variation_by_name("Medium")
    except (OSError, ValueError):
        pass
    draw.text((117 * k, oy + 26 * k), "NORMAL", font=font, fill=(255, 255, 255, 240), anchor="lm")
    return image


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--font", required=True, help="Roboto Condensed TTF for the preview text")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as tmp_dir:
        tmp = Path(tmp_dir)
        to_paa(render_icon(64, tmp), OUT / "voice_level_ca.paa", tmp)
        to_paa(render_preview(render_icon(256, tmp), args.font), OUT / "voice_level_preview.paa", tmp)


if __name__ == "__main__":
    main()
