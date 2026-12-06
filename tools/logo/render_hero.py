"""Blender script: studio hero render of a radio OBJ (from mlod2obj.py) for the TRE logo.

Usage:
  blender -b -P tools/logo/render_hero.py -- <model.obj> <out.png> [size] [samples]

The LCD is lit from behind by an emission mask over its UV rectangle (LCD_UV), as the real display would be.
"""
import math
import sys

import bpy
from mathutils import Euler, Vector

args = sys.argv[sys.argv.index("--") + 1:]
OBJ, OUT = args[0], args[1]
SIZE = int(args[2]) if len(args) > 2 else 1024
SAMPLES = int(args[3]) if len(args) > 3 else 256
YAW = float(args[4]) if len(args) > 4 else 152.0

TEX = 2048
LCD_UV = (1362 / TEX, 1 - 1126 / TEX, 1913 / TEX, 1 - 980 / TEX)  # u0, v0, u1, v1 (v up)
LCD_GLOW = (0.55, 1.0, 0.6, 1)
AMBER = (1.0, 0.62, 0.12, 1)


def setup_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.cycles.samples = SAMPLES
    scene.cycles.use_denoising = True
    scene.render.resolution_x = scene.render.resolution_y = SIZE
    scene.render.film_transparent = False
    scene.view_settings.view_transform = "AgX"
    scene.view_settings.look = "AgX - Medium High Contrast"
    scene.view_settings.exposure = -1.6
    world = bpy.data.worlds.new("world")
    world.use_nodes = True
    world.node_tree.nodes["Background"].inputs[0].default_value = (0.004, 0.005, 0.004, 1)
    world.node_tree.nodes["Background"].inputs[1].default_value = 1.0
    scene.world = world
    return scene


def link(tree, a, b):
    tree.links.new(a, b)


def radio_material(material):
    """Matte rubberised body; keeps the imported base colour texture, adds bump from it and the LCD backlight."""
    material.use_nodes = True
    tree = material.node_tree
    nodes = tree.nodes
    bsdf = next(n for n in nodes if n.type == "BSDF_PRINCIPLED")
    image = next((n for n in nodes if n.type == "TEX_IMAGE"), None)
    bsdf.inputs["Roughness"].default_value = 0.62
    bsdf.inputs["Specular IOR Level"].default_value = 0.35
    if image is None:
        return
    image.interpolation = "Cubic"
    # bump from texture brightness, so the drawn panel lines read as shallow grooves
    bw = nodes.new("ShaderNodeRGBToBW")
    bump = nodes.new("ShaderNodeBump")
    bump.inputs["Strength"].default_value = 0.25
    bump.inputs["Distance"].default_value = 0.0004
    link(tree, image.outputs["Color"], bw.inputs[0])
    link(tree, bw.outputs[0], bump.inputs["Height"])
    link(tree, bump.outputs["Normal"], bsdf.inputs["Normal"])
    # LCD mask from UVs
    uv = nodes.new("ShaderNodeTexCoord")
    sep = nodes.new("ShaderNodeSeparateXYZ")
    link(tree, uv.outputs["UV"], sep.inputs[0])

    def between(socket, lo, hi):
        a = nodes.new("ShaderNodeMath"); a.operation = "GREATER_THAN"; a.inputs[1].default_value = lo
        b = nodes.new("ShaderNodeMath"); b.operation = "LESS_THAN"; b.inputs[1].default_value = hi
        link(tree, socket, a.inputs[0]); link(tree, socket, b.inputs[0])
        m = nodes.new("ShaderNodeMath"); m.operation = "MULTIPLY"
        link(tree, a.outputs[0], m.inputs[0]); link(tree, b.outputs[0], m.inputs[1])
        return m.outputs[0]

    mu = between(sep.outputs["X"], LCD_UV[0], LCD_UV[2])
    mv = between(sep.outputs["Y"], LCD_UV[1], LCD_UV[3])
    mask = nodes.new("ShaderNodeMath"); mask.operation = "MULTIPLY"
    link(tree, mu, mask.inputs[0]); link(tree, mv, mask.inputs[1])
    # emission = texture colour (dark ink stays dark) tinted green, only inside the LCD
    tint = nodes.new("ShaderNodeMix"); tint.data_type = "RGBA"; tint.blend_type = "MULTIPLY"
    tint.inputs["Factor"].default_value = 1.0
    link(tree, image.outputs["Color"], tint.inputs["A"])
    tint.inputs["B"].default_value = LCD_GLOW
    strength = nodes.new("ShaderNodeMath"); strength.operation = "MULTIPLY"; strength.inputs[1].default_value = 3.5
    link(tree, mask.outputs[0], strength.inputs[0])
    link(tree, tint.outputs["Result"], bsdf.inputs["Emission Color"])
    link(tree, strength.outputs[0], bsdf.inputs["Emission Strength"])
    # glass on the LCD: glossy
    gloss = nodes.new("ShaderNodeMapRange")
    gloss.inputs["To Min"].default_value = 0.62
    gloss.inputs["To Max"].default_value = 0.12
    link(tree, mask.outputs[0], gloss.inputs["Value"])
    link(tree, gloss.outputs["Result"], bsdf.inputs["Roughness"])


def area_light(scene, name, location, target, energy, size, colour=(1, 1, 1)):
    data = bpy.data.lights.new(name, "AREA")
    data.energy, data.size, data.color = energy, size, colour
    light = bpy.data.objects.new(name, data)
    light.location = location
    light.rotation_euler = (Vector(target) - Vector(location)).to_track_quat("-Z", "Y").to_euler()
    scene.collection.objects.link(light)
    return light


def main():
    scene = setup_scene()
    bpy.ops.wm.obj_import(filepath=OBJ, forward_axis="NEGATIVE_Z", up_axis="Y")
    meshes = [o for o in scene.objects if o.type == "MESH"]
    for o in meshes:
        for m in o.data.materials:
            radio_material(m)

    # stand the radio up at the origin, turned toward the camera and leaning a little
    pts = [o.matrix_world @ Vector(c) for o in meshes for c in o.bound_box]
    lo = Vector((min(p.x for p in pts), min(p.y for p in pts), min(p.z for p in pts)))
    hi = Vector((max(p.x for p in pts), max(p.y for p in pts), max(p.z for p in pts)))
    print("BBOX", lo, hi)
    pivot = bpy.data.objects.new("pivot", None)
    scene.collection.objects.link(pivot)
    for o in meshes:
        o.parent = pivot
        o.location -= Vector(((lo.x + hi.x) / 2, (lo.y + hi.y) / 2, lo.z))
    pivot.rotation_euler = Euler((math.radians(0), math.radians(-9), math.radians(YAW)))

    height = hi.z - lo.z
    focus = Vector((0, 0, 0.12))  # middle of the body (the model is in metres; the antenna takes the rest)

    cam_data = bpy.data.cameras.new("cam")
    cam_data.lens = 85
    cam_data.dof.use_dof = True
    cam_data.dof.aperture_fstop = 4.0
    cam = bpy.data.objects.new("cam", cam_data)
    scene.collection.objects.link(cam)
    cam.location = focus + Vector((0.07, -0.95, -0.05))
    cam_data.shift_x = -0.17
    cam.rotation_euler = (focus + Vector((0, 0, 0.03)) - cam.location).to_track_quat("-Z", "Y").to_euler()
    cam_data.dof.focus_distance = (focus - cam.location).length
    scene.camera = cam

    s = 0.5  # studio scale in metres
    area_light(scene, "key", (s * 0.9, -s * 1.1, s * 1.2), focus, 30, s * 0.8)
    area_light(scene, "fill", (-s * 1.2, -s * 0.8, s * 0.4), focus, 5, s * 1.2)
    area_light(scene, "rim_amber", (-s * 0.5, s * 0.9, s * 0.9), focus, 40, s * 0.5, AMBER[:3])
    area_light(scene, "rim_cool", (s * 0.7, s * 0.8, s * 0.3), focus, 15, s * 0.4, (0.6, 0.75, 1.0))

    # backdrop: dark floor/wall curve lit by a soft amber pool behind the radio
    bpy.ops.mesh.primitive_plane_add(size=s * 12, location=(0, 0, 0))
    floor = bpy.context.active_object
    mat = bpy.data.materials.new("floor")
    mat.use_nodes = True
    p = mat.node_tree.nodes["Principled BSDF"]
    p.inputs["Base Color"].default_value = (0.008, 0.009, 0.008, 1)
    p.inputs["Roughness"].default_value = 0.5
    floor.data.materials.append(mat)
    bpy.ops.mesh.primitive_plane_add(size=s * 12, location=(0, s * 1.6, s * 3), rotation=(math.radians(90), 0, 0))
    wall = bpy.context.active_object
    wall.data.materials.append(mat)
    area_light(scene, "backdrop_glow", (0, s * 0.6, s * 0.9), (0, s * 1.6, s * 0.9), 6, s * 1.0, AMBER[:3])

    scene.render.filepath = OUT
    bpy.ops.render.render(write_still=True)
    print("RENDERED", OUT)


main()
