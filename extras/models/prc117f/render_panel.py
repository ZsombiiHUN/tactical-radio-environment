"""Run in background Blender on AN-PRC-117F-Field.blend from the TRE root."""
import math
import os
from mathutils import Vector
from pathlib import Path
import subprocess
import tempfile

import bpy

scene = bpy.context.scene
objects = scene.objects
output = Path.cwd() / "addons/sys_prc117f/Data/panel"
output.mkdir(exist_ok=True)
work = tempfile.TemporaryDirectory()
scratch = Path(work.name)


def pivot(name, x, y, z, parts):
    parent = parts[0].parent
    control = bpy.data.objects.new(name, None)
    scene.collection.objects.link(control)
    control.empty_display_size = 0.003
    control.parent = parent
    control.location = (x / 1000, y / 1000, z / 1000)
    for part in parts:
        assert part.parent == parent
        part.parent = control
        part.location -= control.location
    return control


# The caret sits above its font baseline, unlike the other secondary legends.
objects["^"].location.y -= 0.00115
keys = {}
rockers = {}
kdu = objects["KDU casting"].parent
for row, names in enumerate([["0", "1", "2", "3", "left", "right"],
                             ["volume_up", "4", "5", "6", "clr", "pre_up"],
                             ["volume_down", "7", "8", "9", "ent", "pre_down"]]):
    for col, name in enumerate(names):
        x, y = -62.5 + 11 * col, -2 - 10.8 * row
        rocker = row > 0 and col in (0, 5)
        if rocker and row == 2:
            continue
        if rocker:
            y = -18.3
        parts = [o for o in kdu.children if abs(o.location.x * 1000 - x) < 1
                 and abs(o.location.y * 1000 - y) < (7 if rocker else 3)
                 and o.location.z > 0.0114]
        assert len(parts) >= 3, name
        if rocker:
            rockers[name.split("_")[0]] = pivot(name.split("_")[0], x, y, 11, parts)
        else:
            keys[name] = pivot("key_" + name, x, y, 11, parts)

# Keycaps stand proud of fixed collars. Keep the tops flat for screen printing.


font = bpy.data.fonts.load(os.environ.get("PRC117_FONT", "C:/Windows/Fonts/ARIALNB.TTF"))
rubber = bpy.data.materials["Silicone"].copy()
shader = rubber.node_tree.nodes["Principled BSDF"]
shader.inputs["Base Color"].default_value = (.023, .025, .026, 1)
shader.inputs["Roughness"].default_value = .38


def legend(obj, text, x, y, height, max_width):
    data = obj.data
    data.body = text
    data.font = font
    data.offset = data.extrude = data.bevel_depth = 0
    data.space_character = 1.04
    data.size = .004
    obj.scale = (1, 1, 1)
    bpy.context.view_layer.update()
    lo = Vector(obj.bound_box[0])
    hi = Vector(obj.bound_box[6])
    sy = .001 * height / (hi.y - lo.y)
    sx = min(sy, .001 * max_width / (hi.x - lo.x))
    obj.scale = (sx, sy, 1)
    obj.location.x = x * .001 - sx * (hi.x + lo.x) / 2
    obj.location.y = y * .001 - sy * (hi.y + lo.y) / 2


for control in [*keys.values(), *rockers.values()]:
    long_key = control in rockers.values()
    for part in list(control.children):
        if part.active_material.name == "Dull nickel":
            part.parent = kdu
            part.location += control.location
            part.modifiers[0].width = .00032
            continue
        if part.active_material.name == "Silicone":
            part.active_material = rubber
            part.modifiers[0].segments = 6
            if not long_key:
                part.scale.z = 1.85
                part.modifiers[0].width = .00062
                part.location.z += .00036
                continue
        part.location.z += .00095
        if part.type != "FONT":
            continue
        label = part.data.body
        if len(label) == 5 and label[0].isdigit():
            letters = part.copy()
            letters.data = part.data.copy()
            scene.collection.objects.link(letters)
            legend(part, label[0], -1.85, .97, 2.12, 1.35)
            legend(letters, label[2:], .88, .91, 1.37, 3.55)
        elif label in ("+", "-"):
            legend(part, label, 0, 5.6 if label == "+" else -5.6,
                   2.65 if label == "+" else .48, 2.65)
            part.scale.x = .00265 / (part.bound_box[6][0] - part.bound_box[0][0])
        elif long_key:
            legend(part, label, 0, 0, 1.78, 4.65)
        elif part.active_material.name == "Phosphor":
            legend(part, label.upper(), 0, -1.33, 1.32, 4.25)
        else:
            legend(part, label, 0, 0, 2.9 if len(label) == 1 else 2.05, 5.05)

def worn_finish(part, control, index, heavy, rocker):
    # Sample in the moving key's frame so scuffs follow presses and tilts.
    ink = part.type == "FONT"
    mat = part.active_material.copy()
    mat.name = control.name + " " + part.active_material.name
    part.active_material = mat
    nodes = mat.node_tree.nodes
    link = mat.node_tree.links.new
    surface = nodes["Principled BSDF"]
    coords = nodes.new("ShaderNodeTexCoord")
    coords.object = control
    point = coords.outputs["Object"]

    def noise(scale):
        tex = nodes.new("ShaderNodeTexNoise")
        tex.noise_dimensions = "4D"
        tex.inputs["W"].default_value = index * 2.37
        tex.inputs["Scale"].default_value = scale
        tex.inputs["Detail"].default_value = 2
        link(point, tex.inputs["Vector"])
        return tex.outputs["Fac"]

    def gradient(value, stops):
        ramp = nodes.new("ShaderNodeValToRGB")
        link(value, ramp.inputs[0])
        colors = ramp.color_ramp.elements
        colors.remove(colors[1])
        for i, (pos, color) in enumerate(stops):
            stop = colors.new(pos) if i else colors[0]
            stop.position = pos
            stop.color = color
        return ramp.outputs[0]

    base = tuple(surface.inputs["Base Color"].default_value)
    if ink:
        # Thin spots in the print, with a few small chips through to rubber.
        limit = .585 if heavy else .61
        color = gradient(noise(1150), [
            (.32, base), (limit, tuple(c * .76 for c in base[:3]) + (1,)),
            (limit + .11, (.19, .18, .15, 1))])
    else:
        # Finger polish on the contact patches, broken up by fine grey abrasion.
        split = nodes.new("ShaderNodeSeparateXYZ")
        link(point, split.inputs[0])

        def math_node(op, a, b=0):
            node = nodes.new("ShaderNodeMath")
            node.operation = op
            for socket, val in zip(node.inputs, (a, b)):
                if isinstance(val, (float, int)):
                    socket.default_value = val
                else:
                    link(val, socket)
            return node.outputs[0]

        x, y = split.outputs[:2]
        if rocker:
            y = math_node("SUBTRACT", math_node("ABSOLUTE", y), .0056)
        radius = math_node("MULTIPLY", math_node("ADD",
                           math_node("MULTIPLY", x, x), math_node("MULTIPLY", y, y)), 39000)
        patch = math_node("SUBTRACT", noise(430), radius)
        fine = noise(1700)
        polish = math_node("MULTIPLY", patch, 1.0 if heavy else .6)
        link(math_node("SUBTRACT", .48, math_node("MULTIPLY", polish, .48)),
             surface.inputs["Roughness"])
        abrasion = math_node("ADD", fine, math_node("MULTIPLY", polish, .32))
        color = gradient(abrasion, [
            (.32, (.014, .016, .017, 1)), (.55, base),
            (.70, (.049, .048, .044, 1)), (.83, (.135, .125, .103, 1))])
    link(color, surface.inputs["Base Color"])


for index, control in enumerate([*keys.values(), *rockers.values()]):
    rocker = control in rockers.values()
    heavy = rocker or control.name in ("key_ent", "key_clr", "key_left", "key_right")
    for part in control.children:
        if part.type == "FONT" or part.active_material == rubber:
            worn_finish(part, control, index, heavy, rocker)


# A smaller, raking key light gives the collars and rockers contact shadows.
objects["Casting.040"].hide_render = True
objects["Softbox.002"].data.energy = 1.2
objects["Softbox"].data.size = .21
objects["Softbox"].data.energy = 9
objects["Softbox.001"].data.energy = 1.35
objects["Softbox.003"].data.energy = .35

selector = pivot("Mode dial", 21, -16, 11,
                 [objects[f"Terminal.{i}"] for i in range(298, 320)])
bpy.ops.mesh.primitive_cube_add(size=1)
mark = bpy.context.object
mark.name = "Selector index"
mark.parent = selector
mark.location = (0, .00425, .0071)
mark.scale = (.00145, .00335, .00035)
mark.data.materials.append(bpy.data.materials["Screen print"])
# A shared pattern crosses letters and lines on the fixed faceplate.
# Sample the index in dial space so its paint chips rotate with the knob.
def aged_print(frame, logo=False):
    mat = bpy.data.materials["Screen print"].copy()
    mat.name = "Worn print " + ("logo" if logo else frame.name)
    nodes = mat.node_tree.nodes
    link = mat.node_tree.links.new
    surface = nodes["Principled BSDF"]
    coords = nodes.new("ShaderNodeTexCoord")
    coords.object = frame
    coords.location = (-1050, 0)
    mix = nodes.new("ShaderNodeMixRGB")
    mix.location = (-600, 0)
    mix.inputs[0].default_value = .32
    for i, scale in enumerate((1400, 175)):
        tex = nodes.new("ShaderNodeTexNoise")
        tex.location = (-825, 250 - i * 450)
        tex.inputs["Scale"].default_value = scale
        tex.inputs["Detail"].default_value = 2
        link(coords.outputs["Object"], tex.inputs["Vector"])
        link(tex.outputs["Fac"], mix.inputs[i + 1])
    ramp = nodes.new("ShaderNodeValToRGB")
    ramp.location = (-350, 0)
    link(mix.outputs[0], ramp.inputs[0])
    stops = ramp.color_ramp.elements
    stops[0].position = .35
    stops[0].color = surface.inputs["Base Color"].default_value
    stops[1].position = .65 if logo else .70
    stops[1].color = (.042, .049, .036, 1)
    stops.new(.55 if logo else .58).color = (.49, .46, .35, 1)
    link(ramp.outputs[0], surface.inputs["Base Color"])
    surface.inputs["Roughness"].default_value = .64
    return mat


bpy.context.view_layer.update()
panel_print = aged_print(kdu)
brand_print = aged_print(kdu, logo=True)
for part in objects:
    if part.active_material != bpy.data.materials["Screen print"] or part.matrix_world.translation.y >= -.13:
        continue
    if part == mark:
        part.active_material = aged_print(selector)
    elif part.name.startswith(("TRE", "FIELD 117")):
        part.active_material = brand_print
    else:
        part.active_material = panel_print


angles = [math.atan2(objects[label].location.x - .021, objects[label].location.y + .016)
          for label in ["OFF", "PT", "CT", "TD", "RV", "LD", "Z-ALL", "CLR"]]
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
