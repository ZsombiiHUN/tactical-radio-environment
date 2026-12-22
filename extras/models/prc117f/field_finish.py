"""Paint, wear and connector hardware matched to photographs of issued AN/PRC-117F sets.

apply() changes the open scene only. Patterns use world positions, so they run on across separate parts.
"""
import math

import bpy

OLIVE = (.051, .064, .037)
SCUFF = (.30, .31, .26)         # paint rubbed to primer
ALUMINIUM = (.52, .52, .49)
PAINTED = ("receiver", "kdu", "panel", "CARC olive")
TEETH = 24                      # notches around a connector flange


class Nodes:
    """Short forms for building one material around its Principled shader."""

    def __init__(self, mat):
        self.nodes, self.links = mat.node_tree.nodes, mat.node_tree.links
        self.shader = self.nodes["Principled BSDF"]
        self.position = self.nodes.new("ShaderNodeNewGeometry").outputs["Position"]

    def put(self, socket, value):
        if isinstance(value, bpy.types.NodeSocket):
            self.links.new(value, socket)
            return
        for link in list(socket.links):      # a linked socket ignores its own value
            self.links.remove(link)
        socket.default_value = value

    def math(self, op, a, b=0.0):
        node = self.nodes.new("ShaderNodeMath")
        node.operation = op
        self.put(node.inputs[0], a)
        self.put(node.inputs[1], b)
        return node.outputs[0]

    def noise(self, scale, detail=2.0, roughness=.5):
        node = self.nodes.new("ShaderNodeTexNoise")
        self.put(node.inputs["Vector"], self.position)
        for key, value in (("Scale", scale), ("Detail", detail), ("Roughness", roughness)):
            node.inputs[key].default_value = value
        return node.outputs[0]

    def ramp(self, value, low, high, start=0.0, stop=1.0):
        node = self.nodes.new("ShaderNodeMapRange")
        self.put(node.inputs["Value"], value)
        for key, number in (("From Min", low), ("From Max", high), ("To Min", start), ("To Max", stop)):
            node.inputs[key].default_value = number
        return node.outputs["Result"]

    def mix(self, amount, a, b):
        node = self.nodes.new("ShaderNodeMixRGB")
        for socket, value in zip(node.inputs, (amount, a, b)):
            self.put(socket, (*value, 1) if isinstance(value, tuple) else value)
        return node.outputs[0]

    def edges(self, radius):
        """1 on outer edges, 0 on flat areas and in inner corners."""
        bevel = self.nodes.new("ShaderNodeBevel")
        bevel.samples = 6
        bevel.inputs["Radius"].default_value = radius
        dot = self.nodes.new("ShaderNodeVectorMath")
        dot.operation = "DOT_PRODUCT"
        self.links.new(bevel.outputs[0], dot.inputs[0])
        self.links.new(self.nodes.new("ShaderNodeNewGeometry").outputs["Normal"], dot.inputs[1])
        ao = self.nodes.new("ShaderNodeAmbientOcclusion")
        ao.samples = 6
        ao.inputs["Distance"].default_value = .003
        bent = self.ramp(dot.outputs["Value"], .995, .88)
        return self.math("MULTIPLY", bent, self.ramp(ao.outputs["AO"], .6, .85))

    def finish(self, colour, roughness, metallic):
        for key, value in (("Base Color", colour), ("Roughness", roughness), ("Metallic", metallic)):
            self.put(self.shader.inputs[key], (*value, 1) if isinstance(value, tuple) else value)


def paint(mat):
    n = Nodes(mat)
    # The painted maps keep their scratches, stored as metalness. Their blotchy colour is replaced.
    maps = next((x for x in n.nodes if x.type == "TEX_IMAGE" and x.image.name.split(".")[0].endswith("_ORM")), None)
    scratches = 0.0
    if maps:
        split = n.nodes.new("ShaderNodeSeparateColor")
        n.links.new(maps.outputs[0], split.inputs[0])
        scratches = n.ramp(split.outputs[2], .25, .8, 0, .72)
    tone = n.mix(n.ramp(n.noise(28, 3), .35, .65), tuple(c * .92 for c in OLIVE), tuple(c * 1.08 for c in OLIVE))
    tone = n.mix(n.ramp(n.noise(2600, 1), .3, .7, 0, .16), tone, tuple(c * .6 for c in OLIVE))
    # Handling dulls broad areas a little, without a camouflage pattern.
    tone = n.mix(n.ramp(n.noise(75, 6, .65), .52, .75, 0, .16), tone, (.115, .125, .085))
    broken = n.ramp(n.math("ADD", n.noise(420, 6, .7), n.ramp(n.noise(45), .35, .65, -.09, .09)), .50, .60)
    # The section plates are 0.15 mm high, a wide radius would grey their whole border.
    chips = n.math("MULTIPLY", n.edges(.0003 if mat.name == "panel" else .0009), broken)
    if mat.name == "kdu":
        clear = outside_display(n)
        chips = n.math("MULTIPLY", chips, clear)
        tone = n.mix(clear, (.008, .009, .008), tone)
    rubbed = n.math("MAXIMUM", scratches, n.math("MULTIPLY", chips, .85))
    colour = n.mix(rubbed, tone, n.mix(chips, SCUFF, ALUMINIUM))
    rough = n.ramp(n.noise(110, 5), .3, .7, .44, .56)
    n.finish(colour, n.math("SUBTRACT", rough, n.math("MULTIPLY", chips, .14)), n.math("MULTIPLY", chips, .7))


def outside_display(n):
    """0 in the display well, whose narrow dark walls would smear the paint of its rim."""
    split = n.nodes.new("ShaderNodeSeparateXYZ")
    n.links.new(n.position, split.inputs[0])
    away = [n.math("GREATER_THAN", n.math("ABSOLUTE", n.math("SUBTRACT", split.outputs[axis], centre)), half)
            for axis, centre, half in ((0, -.035, .0289), (2, .06164, .0098))]
    return n.math("MAXIMUM", *away)


def handles(mat):
    """Gloss black, worn to aluminium where the handles are grabbed and set down."""
    n = Nodes(mat)
    split = n.nodes.new("ShaderNodeSeparateXYZ")
    n.links.new(n.position, split.inputs[0])
    reach = n.ramp(split.outputs[1], -.140, -.170, -.13, .035)      # front of the radio points to -Y
    spots = n.math("ADD", n.math("ADD", n.noise(330, 9, .72), reach), n.ramp(n.noise(48), .3, .7, -.08, .08))
    bare = n.ramp(spots, .59, .61)
    black = n.mix(n.ramp(n.noise(900, 3), .35, .7), (.011, .011, .012), (.022, .022, .022))
    n.finish(n.mix(bare, black, ALUMINIUM), n.mix(bare, (.36,) * 3, (.33,) * 3), n.math("MULTIPLY", bare, .85))


def rubber(mat):
    n = Nodes(mat)
    dust = n.ramp(n.noise(130, 7, .7), .45, .75, 0, .5)
    n.finish(n.mix(dust, (.019, .021, .024), (.060, .060, .054)), n.ramp(dust, 0, .5, .56, .78), 0.0)


def pad(plate):
    """Blank plate: a coarser, paler coat with the grain rubbed off."""
    mat = plate.active_material.copy()
    mat.name = "Rubbed pad"
    plate.data.materials[0] = mat
    n = Nodes(mat)
    under = n.shader.inputs["Base Color"].links[0].from_socket
    grain = n.math("MULTIPLY", n.ramp(n.noise(1500, 4, .7), .48, .62), n.ramp(n.noise(90, 3), .3, .65, .15, .6))
    n.put(n.shader.inputs["Base Color"], n.mix(grain, under, (.135, .150, .095)))
    n.put(n.shader.inputs["Roughness"], .68)


def flange(ob):
    """Round notched flange in place of an eight-sided nut."""
    old = [v.co.copy() for v in ob.data.vertices]
    r, low, high = max(math.hypot(v.x, v.y) for v in old), min(v.z for v in old), max(v.z for v in old)
    ring = []
    for i in range(TEETH):
        for part, radius in ((0, r), (.18, r), (.36, r), (.54, r), (.6, r * .925), (.94, r * .925)):
            a = (i + part) * 2 * math.pi / TEETH
            ring.append((radius * math.cos(a), radius * math.sin(a)))
    count = len(ring)
    faces = [list(range(count))[::-1], list(range(count, 2 * count))]
    faces += [[i, (i + 1) % count, count + (i + 1) % count, count + i] for i in range(count)]
    me = bpy.data.meshes.new("Flange")
    me.from_pydata([(*p, low) for p in ring] + [(*p, high) for p in ring], [], faces)
    me.materials.append(ob.active_material)
    ob.modifiers.clear()
    ob.data = me


def apply():
    mats, objects = bpy.data.materials, bpy.context.scene.objects
    for name in PAINTED:
        paint(mats[name])
    handles(mats["guard"])
    rubber(mats["Weathered neoprene"])
    pad(objects["Bezel.013"])

    # Section borders are moulded grooves in the paint, not black rubber.
    groove = mats["CARC olive"].copy()
    groove.name = "Panel groove"
    n = Nodes(groove)
    n.finish(tuple(c * .25 for c in OLIVE), .7, 0.0)
    for i in (8, 10, 12, 14, 16):
        objects[f"Bezel.{i:03d}"].data.materials[0] = groove
        plate = objects[f"Bezel.{i + 1:03d}"]
        for axis in (0, 1):             # a 1 mm groove instead of 0.8 mm
            plate.scale[axis] *= 1 - .0004 / plate.dimensions[axis]

    metal = mats["Dull nickel"].node_tree.nodes["Principled BSDF"]
    metal.inputs["Base Color"].default_value = (.46, .46, .43, 1)
    n = Nodes(mats["LCD"])
    n.finish((.20, .32, .235), .24, 0.0)
    nuts = [o for o in objects if o.type == "MESH" and o.name.startswith("Terminal") and len(o.data.vertices) == 16
            and o.active_material.name == "Dull nickel"]
    assert len(nuts) == 6, f"expected six connector nuts, found {len(nuts)}"
    for nut in nuts:
        flange(nut)
