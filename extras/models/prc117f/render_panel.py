"""Run in background Blender on AN-PRC-117F-Field.blend from the TRE root."""
import math
import os
from pathlib import Path
import subprocess
import sys
import tempfile

import bpy

sys.path.insert(0, str(Path(__file__).resolve().parent))
from panel_rig import angles, keys, rockers, scene, selector  # noqa: E402

output = Path.cwd() / "addons/sys_prc117f/Data/panel"
output.mkdir(exist_ok=True)
work = tempfile.TemporaryDirectory()
scratch = Path(work.name)

# Save an editable copy outside the repository before posing the controls.
rig = Path.cwd().parent / "117-TRE.blend"
if not rig.exists():
    bpy.ops.wm.save_as_mainfile(filepath=str(rig), copy=True)

s = scene
c=s.camera
c.parent=None
c.constraints.clear()
tilt = math.radians(4.5)
c.location = (0, -.148 - .4 * math.cos(tilt), .04064 + .4 * math.sin(tilt))
c.rotation_euler=(math.pi/2-tilt,0,0)
c.data.type='ORTHO'
c.data.ortho_scale=0.288
c.data.dof.use_dof=False
c.data.shift_x=c.data.shift_y=0
s.render.resolution_x=2048
s.render.resolution_y=1024
s.render.resolution_percentage=100
s.render.film_transparent=True
s.render.image_settings.file_format='PNG'
s.render.image_settings.color_mode='RGBA'
s.cycles.samples=12
s.cycles.use_denoising=True

def render(name, bounds=None):
    r = scene.render
    r.use_border = r.use_crop_to_border = bool(bounds)
    if bounds:
        left, top, width, height = bounds
        r.border_min_x, r.border_max_x = left / 2048, (left + width) / 2048
        r.border_min_y, r.border_max_y = 1 - (top + height) / 1024, 1 - top / 1024
    path = scratch / (name + ".png")
    r.filepath = str(path)
    bpy.ops.render.render(write_still=True)
    return path


def convert(path, name):
    subprocess.run(["hemtt", "utils", "paa", "convert", path, scratch / (name + ".paa")], check=True)


def crop(path, name, x, y):
    # A nine millimetre square is exactly 64 pixels in the orthographic render.
    left = round(1024 + x * 2048 / 288) - 32 - 528
    top = round(512 - y * 2048 / 288) - 32 - 464
    target = scratch / (name + ".png")
    subprocess.run(["magick", path, "-crop", f"64x64+{left}+{top}", "+repage", target], check=True)
    convert(target, name)


if os.getenv("PRC117_PREVIEW"):
    import shutil
    shutil.copyfile(render("preview"), Path.cwd().parent / "117-new.png")
    raise SystemExit(0)

face = render("face")
convert(face, "face")
for i, angle in enumerate(angles):
    selector.rotation_euler.z = -angle
    convert(render(f"mode{i}", (1109, 562, 128, 128)), f"mode{i}")

for key in keys.values():
    key.location.z -= .001
for direction, sign in [("up", -1), ("down", 1)]:
    for rocker in rockers.values():
        rocker.rotation_euler.x = sign * .12
    image = render(direction, (528, 464, 512, 288))
    if direction == "up":
        for name, key in keys.items():
            crop(image, name, key.location.x * 1000, key.location.y * 1000)
    for name, rocker in rockers.items():
        crop(image, name + "_" + direction, rocker.location.x * 1000, -18.3 - sign * 5.6)

# HEMTT requires a new output path. Finish every render before replacing assets.
for asset in scratch.glob("*.paa"):
    asset.replace(output / asset.name)
