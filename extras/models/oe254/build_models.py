"""Build the OE-254/GRC transit bag (worn as a backpack), the erected mast and the guy stake.

Run from the TRE root:
  blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P extras/models/oe254/build_models.py
Then, if the bag changed: python extras/models/oe254/binarize_bag.py

Dimensions follow TM 11-5985-357-13: nylon roll bag 42 in long and 39 in around with four webbing straps, feed
cone 9.5 m and element tips 12.0 m above ground, elements 30 degrees off vertical. The manual only has a single
shoulder strap; the two shoulder straps here are an addition so that the bag can be worn.

Geometry is built in millimetres in Arma's model axes: x right, y up, z out of the wearer's back. Swapping y and z
gives Blender's axes. The bag has a detailed version (bake source) and low ones, all from the same functions.

Environment:
  HEMTT        path of hemtt, default "hemtt"
  OE254_WORK   keep PNG textures, renders and the .blend in this folder
  OE254_SIZE   bag texture size for quick trials, default 2048
  OE254_ONLY   "bag" or "mast" builds only that part
"""
import math
import os
from pathlib import Path
import struct
import subprocess
import tempfile
import zlib

import bmesh
import bpy
import numpy as np

ADDON = Path.cwd() / "addons/sys_gsa/data/oe254"
SOURCE = Path.cwd() / "extras/models/oe254"
GAME_PATH = "z\\tre\\addons\\sys_gsa\\data\\oe254\\"
SIZE = int(os.environ.get("OE254_SIZE", 2048))
PADDING = 5
BAG_MASS = 19.34
MAST_MASS = 19.34

# Bag placement on the soldier (Y=0 is at the hips), and its shape
Y0, Y1 = -240.0, 827.0              # 42 in
HALF_W, HALF_D = 172.0, 104.0       # soft oval, 39 in around
BACK_Z = 158.0                      # the side against the wearer
CENTRE_Z = BACK_Z + HALF_D
STRAPS = (-140.0, 128.0, 440.0, 712.0)      # heights of the four closing straps
CLOTH, WEBBING, METAL, PAD, TUBE, RUBBER, INK = range(7)
THREAD, LABEL_CLOTH = TUBE, RUBBER            # the bag has its own materials in these places

rng = np.random.default_rng(254)


# ---------------------------------------------------------------- mesh container

class Mesh:
    def __init__(self):
        self.verts, self.faces = [], []         # face: (vertex ids, uv in mm, chart, material)
        self.count = 0

    def add(self, pts):
        first = self.count
        pts = np.asarray(pts, float)
        self.verts.append(pts)
        self.count += len(pts)
        return first

    def points(self):
        return np.concatenate(self.verts)

    def grid(self, pts, uv, chart, mat, close_u=False):
        """pts, uv: (rows, columns, 3 or 2). Columns run counter-clockwise seen from outside, rows upwards."""
        rows, cols = pts.shape[:2]
        first = self.add(pts.reshape(-1, 3))
        for j in range(rows - 1):
            for i in range(cols - 1):
                a, b = first + j * cols + i, first + (j + 1) * cols + i
                chart_name = chart(j, i) if callable(chart) else chart
                self.faces.append(([a, a + 1, b + 1, b], np.array([uv[j, i], uv[j, i + 1], uv[j + 1, i + 1],
                                                                   uv[j + 1, i]]), chart_name, mat))
        return first

    def put(self, ids, uv, chart, mat):
        """Corners counter-clockwise in Arma's left-handed axes, which is clockwise once in Blender's."""
        self.faces.append((ids[::-1], uv[::-1], chart, mat))

    def sweep(self, name, path, normal, profile, mat, caps=True, ends=(1.0, 1.0)):
        """Profile (side, out) counter-clockwise carried along a path. `normal`: outward direction per point."""
        path, normal = np.asarray(path, float), np.asarray(normal, float)
        t = np.gradient(path, axis=0)
        t /= np.linalg.norm(t, axis=1, keepdims=True)
        normal = normal - t * (normal * t).sum(1, keepdims=True)
        normal /= np.linalg.norm(normal, axis=1, keepdims=True)
        side = np.cross(normal, t)              # left-handed axes: right of the direction of travel
        profile = np.asarray(profile, float)
        k = len(profile)
        scale = np.ones(len(path))
        scale[0], scale[-1] = ends
        pts = (path[:, None] + side[:, None] * profile[None, :, :1] * scale[:, None, None]
               + normal[:, None] * profile[None, :, 1:])
        length = np.concatenate(([0], np.cumsum(np.linalg.norm(np.diff(path, axis=0), axis=1))))
        around = np.concatenate(([0], np.cumsum(np.linalg.norm(np.roll(profile, -1, 0) - profile, axis=1))))
        first = self.add(pts.reshape(-1, 3))
        for j in range(len(path) - 1):
            for i in range(k):
                n = (i + 1) % k
                a, b = first + j * k, first + (j + 1) * k
                uv = np.array([(around[i], length[j]), (around[i + 1], length[j]), (around[i + 1], length[j + 1]),
                               (around[i], length[j + 1])])
                self.put([a + i, a + n, b + n, b + i], uv, name, mat)
        if caps:
            self.put([first + i for i in range(k)][::-1], profile[::-1], name + " cap", mat)
            last = first + (len(path) - 1) * k
            self.put([last + i for i in range(k)], profile, name + " cap", mat)

    def box(self, name, centre, size, mat, bevel=0.0, axes=np.eye(3)):
        """Box with chamfered edges around z. `axes` rows: directions of its x, y and z."""
        w, h, d = np.array(size) / 2
        b = min(bevel, w * .9, h * .9)
        ring = np.array([(w, -h + b), (w, h - b), (w - b, h), (-w + b, h), (-w, h - b), (-w, -h + b), (-w + b, -h),
                         (w - b, -h)]) if b else np.array([(w, -h), (w, h), (-w, h), (-w, -h)])
        axes = np.asarray(axes, float)
        levels = [(-d, 1.0)] + ([(d - b, 1.0), (d, None)] if b else [(d, 1.0)])
        rings = []
        for z, s in levels:
            r = ring if s else ring * ((w - b) / w, (h - b) / h)
            rings.append(np.asarray(centre) + r[:, :1] * axes[0] + r[:, 1:] * axes[1] + z * axes[2])
        k = len(ring)
        around = np.concatenate(([0], np.cumsum(np.linalg.norm(np.roll(ring, -1, 0) - ring, axis=1))))
        first = self.add(np.concatenate(rings))
        for j in range(len(rings) - 1):
            for i in range(k):
                n = (i + 1) % k
                a, c = first + j * k, first + (j + 1) * k
                uv = np.array([(around[i], j * 2 * d), (around[i + 1], j * 2 * d), (around[i + 1], j * 2 * d + 2 * d),
                               (around[i], j * 2 * d + 2 * d)])
                self.put([a + i, a + n, c + n, c + i], uv, name + " side", mat)
        top = first + (len(rings) - 1) * k
        self.put([top + i for i in range(k)], ring, name, mat)
        self.put([first + i for i in range(k)][::-1], ring[::-1], name + " under", mat)

    def tube(self, name, a, b, r0, r1, n, mat, caps=True, steps=1, squash=1.0):
        a, b = np.array(a, float), np.array(b, float)
        path = a + (b - a) * np.linspace(0, 1, steps + 1)[:, None]
        self.pipe(name, path, np.linspace(r0, r1, steps + 1), n, mat, caps, squash)

    def pipe(self, name, path, radius, n, mat, caps=True, squash=1.0):
        """`squash` shortens the texture along the pipe."""
        path = np.asarray(path, float)
        radius = np.broadcast_to(np.asarray(radius, float), len(path))
        t = np.gradient(path, axis=0)
        t /= np.linalg.norm(t, axis=1, keepdims=True)
        up = np.cross(t[0], np.eye(3)[np.abs(t[0]).argmin()])
        length = np.concatenate(([0], np.cumsum(np.linalg.norm(np.diff(path, axis=0), axis=1))))
        length = length * squash
        angle = np.arange(n) * 2 * math.pi / n
        ids = []
        for p, d, r in zip(path, t, radius):
            up = up - d * (up @ d)
            up /= np.linalg.norm(up)
            side = np.cross(up, d)
            ids.append(self.add(p + r * (np.cos(angle)[:, None] * side + np.sin(angle)[:, None] * up)))
        r = radius.max()
        for (a, la), (b, lb) in zip(zip(ids, length), zip(ids[1:], length[1:])):
            for i in range(n):
                m = (i + 1) % n
                u0, u1 = -i * 2 * math.pi * r / n, -(i + 1) * 2 * math.pi * r / n     # text reads from outside
                self.put([a + i, a + m, b + m, b + i], np.array([(u0, la), (u1, la), (u1, lb), (u0, lb)]),
                                   name, mat)
        if caps:
            disc = np.column_stack((np.cos(angle), np.sin(angle)))
            self.put([ids[0] + i for i in range(n)][::-1], disc[::-1] * radius[0], name + " end", mat)
            self.put([ids[-1] + i for i in range(n)], disc * radius[-1], name + " end", mat)


# ---------------------------------------------------------------- bag shape

def noise(u, v, cells_u, cells_v, seed):
    """Smooth value noise, periodic in u (0..1)."""
    table = np.random.default_rng(seed).normal(size=(cells_v + 3, cells_u))
    x, y = (u % 1) * cells_u, np.clip(v, 0, 1) * cells_v
    i, j = np.floor(x).astype(int), np.floor(y).astype(int)
    fx, fy = x - i, y - j
    fx, fy = fx * fx * (3 - 2 * fx), fy * fy * (3 - 2 * fy)
    i0, i1 = i % cells_u, (i + 1) % cells_u
    return ((table[j, i0] * (1 - fx) + table[j, i1] * fx) * (1 - fy)
            + (table[j + 1, i0] * (1 - fx) + table[j + 1, i1] * fx) * fy)


def outline(a):
    """Superellipse of the rolled bag, flatter on the wearer's side. a=0 points right, pi/2 out of the back."""
    c, s = np.cos(a), np.sin(a)
    n = np.where(s < 0, 3.6, 2.35)
    r = (np.abs(c) ** n + np.abs(s) ** n) ** (-1 / n)
    return HALF_W * r * c, HALF_D * r * s


LABEL_AT = -42.0, 292.0      # sewn label: mm from the middle of the back, height
SEAM = 2.05         # angle of the overlapping flap edge, on the outside left of the middle


END_POWER, END_ROUND = 12, 2.2      # shape of the pillow ends
END_FOLD = CENTRE_Z + 14            # the cloth folded over an end stops here, with a bound edge
AROUND = 157.0                      # mm along the cloth per radian, on average


def creases():
    """Single folds in the cloth: (around mm, height, direction, half length, width, bend, depth)."""
    pick = np.random.default_rng(71)
    out = []
    edges = [(h, side) for h in STRAPS for side in (-1, 1)]
    for h, side in edges:                       # pulled in by the straps
        for _ in range(30):
            half = pick.uniform(16, 30) * pick.choice((1, 1, 1.9))
            lean = pick.normal(0, .42)
            out.append((pick.uniform(0, 2 * math.pi) * AROUND, h + side * (22 + half * .8), math.pi / 2 + lean, half,
                        pick.uniform(2.6, 6.5), pick.normal(0, 5), pick.uniform(2.2, 5.5)))
    for low, high in zip((Y0 + 40, *STRAPS), (*STRAPS, Y1 - 40)):    # slack between the straps
        for _ in range(max(2, int((high - low) / 24))):
            out.append((pick.uniform(.1, 3.2) * AROUND, pick.uniform(low + 45, max(high - 45, low + 46)),
                        pick.normal(0, .5), pick.uniform(35, 105), pick.uniform(5, 12), pick.normal(0, 13),
                        pick.uniform(3, 6.5)))
    for _ in range(46):                         # puckers along the sewn edge
        half = pick.uniform(14, 38)
        side = pick.choice((-1, 1))
        out.append((SEAM * AROUND + side * (13 + half * .8), pick.uniform(Y0 + 60, Y1 - 60), pick.normal(0, .35), half,
                    pick.uniform(4, 8), pick.normal(0, 4), pick.uniform(1.8, 4)))
    return out


def folded(a, y):
    """Height of all single folds: a rounded ridge with a hollow on one side, running out at both ends."""
    around, total = 2 * math.pi * AROUND, np.zeros_like(a)
    for at, height, way, half, width, bend, depth in creases():
        du = (a * AROUND - at + around / 2) % around - around / 2
        dy = y - height
        near = np.nonzero((np.abs(dy) < half + 4 * width) & (np.abs(du) < half + 4 * width))
        du, dy = du[near], dy[near]
        along = (du * math.cos(way) + dy * math.sin(way)) / half
        across = -du * math.sin(way) + dy * math.cos(way) - bend * along ** 2
        fade = np.clip(1 - along ** 2, 0, 1) ** 1.3
        thin = width * (.55 + .45 * fade)
        total[near] += 1.5 * depth * fade * (np.exp(-np.abs(across / thin) ** 1.4) - .7 * np.exp(-((across / thin - 1.7) / .9) ** 2))
    return 10 * np.tanh(total / 10)


def away(p):
    """Unit vectors out of the bag at points on its side."""
    p = np.atleast_2d(p)
    out = np.column_stack((p[:, 0], np.zeros(len(p)), (p[:, 2] - CENTRE_Z) * (HALF_W / HALF_D) ** 1.5))
    return out / np.linalg.norm(out, axis=1, keepdims=True)


def on_side(a, y, lift):
    """Points `lift` mm above the smooth cloth, and the directions out of it."""
    a, y = np.broadcast_arrays(np.asarray(a, float), np.asarray(y, float))
    p = body(np.mod(a, 2 * math.pi), y, False)
    out = away(p)
    return p + out * np.broadcast_to(lift, len(p))[:, None], out


def along_cloth(a, y, step=2.0):
    """Even points on the smooth cloth along a course, and its true directions out, also on the ends."""
    p = body(a, y, False)
    s = np.concatenate(([0], np.cumsum(np.linalg.norm(np.diff(p, axis=0), axis=1))))
    even = np.linspace(0, s[-1], int(s[-1] / step))
    a, y = np.interp(even, s, a), np.interp(even, s, y)
    p = body(a, y, False)
    h = np.minimum(.5, np.minimum(Y1 - y, y - Y0) * .4)
    out = np.cross(body(a, y + h, False) - body(a, y - h, False), body(a + .01, y, False) - body(a - .01, y, False))
    out /= np.linalg.norm(out, axis=1, keepdims=True)
    centre = np.column_stack((np.zeros(len(p)), np.clip(p[:, 1], Y0 + 90, Y1 - 90), np.full(len(p), CENTRE_Z)))
    return p, out * np.sign(((p - centre) * out).sum(1, keepdims=True))


def end_heights(n):
    """Heights from strap to end, dense where the cloth turns over."""
    return 1 - np.geomspace(1, 2e-6, n)


def flap_edge():
    """From the folded cloth of one end to the other."""
    half = (Y1 - Y0) / 2
    s = end_heights(1500)
    y = (Y0 + Y1) / 2 + half * np.concatenate((-s[::-1], s))
    keep = body(np.full(len(y), SEAM), y, False)[:, 2] > END_FOLD + 3
    return along_cloth(np.full(keep.sum(), SEAM), y[keep])


def end_edge(end):
    """Across an end from side to side, where the plane of the fold cuts the cloth."""
    half, x = (Y1 - Y0) / 2, np.linspace(-.9, .9, 181) * HALF_W
    a = np.arctan2((END_FOLD - CENTRE_Z) / HALF_D, x / HALF_W)
    y = (Y0 + Y1) / 2 + end * half * (.86 + .14 * end_heights(1200))
    result = []
    for angle, far in zip(a, x):
        p = body(np.full(len(y), angle), y, False)
        reach = np.hypot(p[:, 0], p[:, 2] - CENTRE_Z)
        result.append(np.interp(-math.hypot(far, END_FOLD - CENTRE_Z), -reach, y))
    return along_cloth(a, np.array(result))


def body(a, y, detail):
    """Surface of the bag at angle a and height y (arrays). `detail` adds the folds that only go into the maps."""
    v = (y - Y0) / (Y1 - Y0)
    u = a / (2 * math.pi)
    x, z = outline(a)
    # Pillow ends: the cloth is folded over the ends of the mast sections
    s = np.abs(2 * v - 1)
    end = np.clip(1 - s ** END_POWER, 0, 1) ** (1 / END_ROUND)
    push = np.zeros_like(a)
    # Pulled in by the straps, bulging between them
    near = np.full_like(a, 1e9)
    for h in STRAPS:
        near = np.minimum(near, np.abs(y - h))
        push -= 15 * np.exp(-((y - h) / 36) ** 2)
    outside = .35 + .65 * np.clip(np.sin(a) + .45, 0, 1)
    push += 6 * np.clip(near / 130, 0, 1) * outside
    # Mast sections show through the cloth
    ridge = np.cos(17 * a + .5 * noise(u, v, 5, 3, 1)) * (.6 + .4 * np.cos(3 * a + 1))
    push += 2.6 * ridge * outside * (1 - .5 * np.exp(-(near / 40) ** 2))
    push += 4.5 * noise(u, v, 6, 7, 2) * outside
    rise = np.zeros_like(a)
    if detail:
        smooth = push.copy()
        # Folds, less where the binding holds the cloth flat
        edge = (a - SEAM) * AROUND
        push += folded(a, y) * outside * np.clip((np.abs(edge) - 9) / 12, .1, 1)
        # Soft crumpling, stronger in some places than in others
        rough = np.clip(.5 + .6 * noise(u, v, 7, 9, 5), .1, 1.4)
        warp = v + .012 * noise(u, v, 9, 9, 6)
        push += 1.5 * (np.clip(1 - np.abs(noise(u + .2 * v, warp, 17, 30, 8)), 0, 1) ** 2 - .4) * rough
        push += .45 * noise(u, v, 120, 130, 9)
        # Gathers of the folded ends, flat where the binding is sewn on
        gather = np.clip((s - .86) / .09, 0, 1) * np.clip(end / .35, 0, 1)
        gather *= np.clip((np.abs(CENTRE_Z + z * end - END_FOLD) - 10) / 14, 0, 1)
        pick = np.random.default_rng(12)
        for at, wide, high in zip(pick.uniform(0, 2 * math.pi, 19), pick.uniform(.03, .11, 19), pick.uniform(2, 5.5, 19)):
            turn = (a - at - .25 * noise(u * 0 + .2, v, 4, 9, 11) + math.pi) % (2 * math.pi) - math.pi
            ridge = high * (np.exp(-(turn / wide) ** 2) - .5 * np.exp(-((turn / wide - 1.7)) ** 2)) * gather
            push += .6 * ridge
            rise += .7 * ridge * end
        # Flat under the straps
        push = smooth + (push - smooth) * np.clip((near - 17) / 16, 0, 1)
        # The outer flap lies on the layer below
        push += 2.4 / (1 + np.exp(np.clip(-(8 - edge) / 1.2, -40, 40))) * np.exp(-np.clip(-edge, 0, None) / 260)
    length = np.hypot(x, z)
    grow = 1 + push / length
    out = np.stack((x * end * grow, y, CENTRE_Z + z * end * grow), -1)
    if detail:
        # Upper layer of the end, up to its bound edge
        rise += 2.4 / (1 + np.exp(np.clip(-(out[..., 2] - END_FOLD) / 1.0, -40, 40))) * np.clip((s - .84) / .05, 0, 1)
        out[..., 1] += rise * np.sign(2 * v - 1)
    return out


def spline(points, n):
    """Catmull-Rom through the points, n samples at even distances."""
    p = np.asarray(points, float)
    p = np.concatenate(([2 * p[0] - p[1]], p, [2 * p[-1] - p[-2]]))
    out = []
    for i in range(1, len(p) - 2):
        t = np.linspace(0, 1, 40, endpoint=False)[:, None]
        a, b, c, d = p[i - 1:i + 3]
        out.append(.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t ** 2 + (3 * b - a - 3 * c + d) * t ** 3))
    out = np.concatenate(out + [p[-2:-1]])
    s = np.concatenate(([0], np.cumsum(np.linalg.norm(np.diff(out, axis=0), axis=1))))
    even = np.linspace(0, s[-1], n)
    return np.column_stack([np.interp(even, s, out[:, k]) for k in range(3)])


def webbing(width, thick, high):
    """Strap cross-section (side, out), counter-clockwise in (side, out)."""
    w, t = width / 2, thick
    if high:
        ribs = max(3, round((width - 8) / 5))
        top = []
        for x in np.linspace(w - 3.5, -w + 3.5, 4 * ribs + 1):
            top.append((x, t + .32 * math.cos((x + w - 3.5) / (width - 7) * 2 * math.pi * ribs)))
        return [(-w + .8, 0), (w - .8, 0), (w, .4 * t), (w, .7 * t), (w - 1, t * 1.08), *top, (-w + 1, t * 1.08),
                (-w, .7 * t), (-w, .4 * t)]
    return [(-w, 0), (w, 0), (w, t), (-w, t)]


def sew(m, path, out, every=6.5):
    """Lock stitches along a path, only for the bake source."""
    path, out = np.asarray(path, float), np.asarray(out, float)
    s = np.concatenate(([0], np.cumsum(np.linalg.norm(np.diff(path, axis=0), axis=1))))
    for at in np.arange(every / 2, s[-1], every):
        p, q, up = (np.array([np.interp(d, s, of[:, k]) for k in range(3)])
                    for d, of in ((at - 1.9, path), (at + 1.9, path), (at, out)))
        way = (q - p) / np.linalg.norm(q - p)
        up = up - way * (up @ way)
        up /= np.linalg.norm(up)
        m.box("stitch", (p + q) / 2 + up * .25, (4.0, 1.25, 1.1), THREAD, .35, np.array([way, np.cross(up, way), up]))


def sew_box(m, centre, wide, tall, right, up, out):
    """Square with a cross, as webbing is sewn down."""
    centre, right, up, out = (np.asarray(v, float) for v in (centre, right, up, out))
    c = [centre + right * x * wide / 2 + up * y * tall / 2 for x, y in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
    for p, q in ((0, 1), (1, 2), (2, 3), (3, 0), (0, 2), (1, 3)):
        sew(m, [c[p], c[q]], [out, out], 5.5)


def eyelet(m, centre, out):
    centre, out = np.asarray(centre, float), np.asarray(out, float)
    side = np.cross(out, (1.0, 0, 0) if abs(out[0]) < .7 else (0, 1.0, 0))
    side /= np.linalg.norm(side)
    turn = np.linspace(0, 2 * math.pi, 25)[:, None]
    m.pipe("eyelet", centre + 8.5 * (np.cos(turn) * side + np.sin(turn) * np.cross(out, side)), 2.6, 8, METAL, False)
    m.tube("eyelet hole", centre - out * 2, centre + out * .8, 6.5, 6.5, 16, INK)


def buckle(m, name, x, y, z, high, right=(1, 0, 0), out=(0, 0, 1), scale=1.0):
    """Ladder-lock slide."""
    right, out = np.array(right, float), np.array(out, float)
    right /= np.linalg.norm(right)
    up = np.cross(out, right)
    axes = np.array([right, up, out])
    at = lambda a, b, c: np.array((x, y, z)) + scale * (a * right + b * up + c * out)
    bevel = 1.3 * scale
    if high is None:
        m.box(name, at(0, 0, 3), np.array((56, 40, 6)) * scale, METAL, 0, axes)
        return
    for s in (-1, 1):
        m.box(f"{name} rail", at(0, s * 17, 3), np.array((56, 6, 6)) * scale, METAL, bevel if high else 0, axes)
        m.box(f"{name} post", at(s * 25, 0, 3), np.array((6, 29, 6)) * scale, METAL, bevel if high else 0, axes)
    m.box(f"{name} bar", at(0, 0, 4.4), np.array((45, 6, 5)) * scale, METAL, bevel if high else 0, axes)


# Path of the left shoulder strap on the body (mirrored for the right one)
SHOULDER = [(62, 512, 166), (72, 546, 128), (80, 564, 84), (92, 562, 38), (108, 530, -20), (122, 478, -66),
            (138, 410, -93), (149, 350, -101)]
LOWER = [(149, 366, -106), (157, 312, -100), (166, 262, -64), (163, 230, -18), (150, 212, 40), (132, 202, 98),
         (118, 196, 160)]


def radial(path):
    """Away from the middle of the chest."""
    p = np.asarray(path)
    centre = np.column_stack((p[:, 0] * .45, np.clip(p[:, 1], 150, 440), np.full(len(p), 30.0)))
    return p - centre


def bag(level):
    """level -1: bake source, 0.. visual LODs."""
    m = Mesh()
    high = level < 0
    # Rows of the bag body, denser at the straps and the ends
    if high:
        shrink = SIZE / 2048
        rows, cols = int(1000 * max(shrink, .5)), int(960 * max(shrink, .5))
        t = np.linspace(-1, 1, rows)
        y = (Y0 + Y1) / 2 + (Y1 - Y0) / 2 * np.sign(t) * (1 - (1 - np.abs(t)) ** 1.25)
    else:
        cols = (64, 32, 16, 12, 10, 8)[level]
        marks = [Y0, Y0 + 1.5, Y0 + 9, Y0 + 26, Y0 + 55] if level else \
            [Y0, Y0 + .6, Y0 + 3, Y0 + 8, Y0 + 16, Y0 + 26, Y0 + 40, Y0 + 58]
        marks += [Y0 + Y1 - q for q in marks]
        if level < 4:
            for h in STRAPS:
                marks += [h - 44, h - 21, h + 21, h + 44] if level < 2 else [h - 40, h, h + 40] if level < 3 else [h]
        if level in (0, 1, 3):
            marks += [(a + b) / 2 for a, b in zip(STRAPS, STRAPS[1:])]
        if level == 0:
            for a, b in zip(STRAPS, STRAPS[1:]):
                marks += [a + (b - a) * q for q in (.3, .7)]
        y = np.array(sorted(marks))
        if level == 3:
            y = np.array(sorted(set(marks) - {Y0 + 1.5, Y1 - 1.5, Y0 + 26, Y1 - 26}))
        if level >= 4:
            y = np.array([Y0, Y0 + 9, Y0 + 55, 294, Y1 - 55, Y1 - 9, Y1])
    a = np.linspace(0, 2 * math.pi, cols + 1) - math.pi / 2       # starts in the middle of the wearer's side
    aa, yy = np.meshgrid(a, y)
    pts = body(np.mod(aa, 2 * math.pi), yy, high)
    pts[:, -1] = pts[:, 0]
    pts[0], pts[-1] = (0, Y0, CENTRE_Z), (0, Y1, CENTRE_Z)
    # Unrolled cloth, with the ends as discs
    arc = np.interp(a, np.linspace(a[0], a[-1], 400), np.concatenate(([0], np.cumsum(np.hypot(
        *np.diff(np.array(outline(np.linspace(a[0], a[-1], 400))), axis=1))))))
    unrolled = np.stack((np.broadcast_to(arc, yy.shape), yy), -1)
    flat = pts[..., [0, 2]]
    limit = 26.0 if not high else 26.0
    is_end = lambda j: y[j + 1] <= Y0 + limit + .1 or y[j] >= Y1 - limit - .1
    if high:
        first = m.add(pts.reshape(-1, 3))
        m.dense = (first, len(y), cols + 1)
    else:
        first = m.add(pts.reshape(-1, 3))
        for j in range(len(y) - 1):
            for i in range(cols):
                p, q = first + j * (cols + 1) + i, first + (j + 1) * (cols + 1) + i
                source = flat if is_end(j) else unrolled
                uv = np.array([source[j, i], source[j, i + 1], source[j + 1, i + 1], source[j + 1, i]])
                top = y[j] > 0
                if is_end(j):
                    chart = "end top" if top else "end bottom"
                    if not top:
                        uv = uv * (1, -1)
                else:
                    chart = "cloth back" if a[i] < math.pi / 2 - .01 and a[i] >= 0 - .01 or \
                        math.pi / 2 - .01 <= a[i] < math.pi - .01 else "cloth wearer"
                    if chart == "cloth wearer" and a[i] < 0:
                        uv = uv + (arc[-1], 0)
                m.faces.append(([p, p + 1, q + 1, q], uv, chart, CLOTH))

    # Closing straps, following the drawn-in cloth
    n = 160 if high else (64, 32, 16, 12, 0, 0)[level]
    if n:
        ring = np.linspace(0, 2 * math.pi, n + 1)
        for h in STRAPS:
            p = body(np.mod(ring, 2 * math.pi), np.full(n + 1, h), False)
            x, z = p[:, 0], p[:, 2] - CENTRE_Z
            p[:, 1] += 1.6 * np.sin(2 * ring + h)
            p[-1] = p[0]
            out = np.column_stack((x, np.zeros_like(x), z * (HALF_W / HALF_D) ** 1.5))
            p += out / np.linalg.norm(out, axis=1, keepdims=True) * (2.2 if high else 2.6)
            m.sweep(f"strap {h:.0f}" if level < 2 else "strap", p, out, webbing(44, 2.6, high), WEBBING, caps=False)
            if level < 2:
                at = 1.27
                centre, out = on_side([at], [h], 5.5)
                centre, normal = centre[0], out[0]
                buckle(m, "buckle", *centre, high, (0, 1, 0), normal)
                # The loose end lies on the strap, held by a sewn loop, and stands off a little at its tip
                which = STRAPS.index(h)
                size, droop, lift = (128, 104, 141, 112)[which], (5, -4, 9, 3)[which], (5, 9, 4, 7)[which]
                along = np.linspace(0, 1, 40 if high else (10, 6)[level])
                turn = at + (6 + along * size) / AROUND
                tail, out = on_side(turn, h - droop * np.clip(along - .45, 0, 1) ** 1.5 * 2.4,
                                    5.7 + 5 * np.exp(-along / .1) + lift * np.clip((along - .6) / .4, 0, 1) ** 2)
                m.sweep(f"tail {which}" if level < 1 else "tail", tail, out, webbing(38, 2.2, high), WEBBING)
                loop, out = on_side([at + (6 + .46 * size) / AROUND], [h], 6.4)
                axes = np.array([np.cross((0, 1, 0), out[0]), (0, 1, 0), out[0]])
                m.box("keeper", loop[0], (17, 50, 6.6), WEBBING, 1.2 if high else 0, axes)
                if high:
                    # Hem folded over at the tip
                    m.sweep("hem", tail[-6:] + 2.2 * away(tail[-6:]), away(tail[-6:]), webbing(38, 2, True), WEBBING)
                    sew_box(m, tail[-3] + 4.4 * away(tail[-3])[0], 26, 9, (0, 1, 0), axes[0], away(tail[-3])[0])

    # Bound edges: of the outer flap, and of the cloth folded over both ends
    if level < 2:
        for name, course in (("binding", flap_edge()), ("binding end", end_edge(-1)), ("binding end", end_edge(1))):
            path, out = course
            # Runs flat under the closing straps
            under = np.min([np.abs(path[:, 1] - h) for h in STRAPS], axis=0)
            path = path + out * (.3 + (3.6 if name == "binding" else 2.0) * np.clip((under - 24) / 18, 0, 1))[:, None]
            if name == "binding end":
                run = np.minimum(np.arange(len(path)), np.arange(len(path))[::-1]) * 2.0
                path = path - out * (6.5 * np.clip(1 - run / 26, 0, 1) ** 1.5)[:, None]
            # Its sides go into the cloth, so that no gap shows where the coarse models differ from it
            tape = [(across, up if up > 0 else -5) for across, up in webbing(25, 2.0, high)]
            step = 3 if high else (10, 24)[level]
            keep = np.unique(np.append(np.arange(0, len(path), step), len(path) - 1))
            m.sweep(name, path[keep], out[keep], tape, WEBBING)
            if high:
                way = np.gradient(path, axis=0)
                side = np.cross(out, way)
                side /= np.linalg.norm(side, axis=1, keepdims=True)
                free = np.nonzero(under > 23)[0]
                for part in np.split(free, np.nonzero(np.diff(free) > 1)[0] + 1):
                    for off in (-9, 9):
                        if len(part) > 2:
                            sew(m, (path + side * off + out * 2.1)[part], out[part])
        if high:
            # Sewn label with the reference to the manual, printed in textures()
            spread = np.linspace(-41, 41, 24)
            path, out = on_side(math.pi / 2 + (LABEL_AT[0] + spread) / AROUND, LABEL_AT[1], 5.0)
            m.sweep("label", path, out, [(-24, 0), (24, 0), (24, 1.2), (-24, 1.2)], LABEL_CLOTH)
            for off in (-21.5, 21.5):
                sew(m, path + out * 1.2 + np.array((0, off, 0)), out, 5)
            # Drain eyelets in the lower end
            for x in (-62, 62):
                part = np.hypot(x / HALF_W, 34 / HALF_D)
                low = (Y0 + Y1) / 2 - (1 - part ** END_ROUND) ** (1 / END_POWER) * (Y1 - Y0) / 2
                eyelet(m, (x, low - 2, CENTRE_Z - 34), (0, -1, 0))

    # Shoulder harness
    for s in (-1, 1):
        flip = np.array((s, 1, 1))
        steps = 90 if high else (18, 12, 8, 6, 5, 4)[level]
        path = spline(SHOULDER, steps) * flip
        w, t = 31, 11
        profile = ([(-w + 2, 0), (w - 2, 0), (w, 3), (w, t - 4), (w - 2, t - 2.5), (w - 5, t - 2), (w - 9, t), (0, t + 1),
                    (-w + 9, t), (-w + 5, t - 2), (-w + 2, t - 2.5), (-w, t - 4), (-w, 3)] if high else
                   [(-w, 0), (w, 0), (w, t - 3), (w - 9, t), (-w + 9, t), (-w, t - 3)] if level < 2 else
                   [(-w, 0), (w, 0), (w, t), (-w, t)])
        m.sweep("pad", path, radial(path * flip) * flip, profile, PAD, ends=(.9, .72))
        steps = 90 if high else (16, 11, 8, 6, 5, 4)[level]
        path = spline(LOWER, steps) * flip
        m.sweep("sling", path, radial(path * flip) * flip, webbing(36, 2.8, high), WEBBING)
        if level < 2:
            # Webbing sewn along the pad, and the adjuster at its lower end
            path = spline(SHOULDER, 90 if high else (18, 12)[level]) * flip
            out = radial(path * flip) * flip
            unit = out / np.linalg.norm(out, axis=1, keepdims=True)
            m.sweep("pad webbing", path + unit * (t + .2), out, webbing(26, 2.2, high), WEBBING)
            if high:
                way = np.gradient(path, axis=0)
                way /= np.linalg.norm(way, axis=1, keepdims=True)
                across = np.cross(unit, way)
                across /= np.linalg.norm(across, axis=1, keepdims=True)
                for off, up in ((-24, t - 1.4), (24, t - 1.4), (-10.5, t + 2.5), (10.5, t + 2.5)):
                    sew(m, (path + across * off * (.9 if abs(off) > 20 else 1) + unit * up)[3:-3], unit[3:-3])
            p = np.array(SHOULDER[-1]) * flip
            out = radial([np.array(SHOULDER[-1])])[0] * flip
            out[1] = 0
            out /= np.linalg.norm(out)
            buckle(m, "adjuster", *(p + out * 7), high, np.cross((0, 1, 0), out), out, .86)
        # Patches that take the harness on the bag
        if level < 3:
            m.box("anchor", (s * 62, 500, 160), (74, 66, 7), WEBBING, 1.5 if high else 0,
                  np.array([(-1, 0, 0), (0, 1, 0), (0, 0, -1)]))
            if high:
                sew_box(m, (s * 62, 500, 156.3), 60, 52, (1, 0, 0), (0, 1, 0), (0, 0, -1))
                sew_box(m, (s * 116, 196, 159.3), 38, 34, (1, 0, 0), (0, 1, 0), (0, 0, -1))
            m.box("anchor low", (s * 116, 196, 163), (50, 46, 7), WEBBING, 1.5 if high else 0,
                  np.array([(-1, 0, 0), (0, 1, 0), (0, 0, -1)]))
    # Carrying handle on top of the upper straps
    if level < 2:
        hp = np.linspace(0, 1, 40 if high else 9)
        yh = STRAPS[1] + (STRAPS[2] - STRAPS[1]) * hp
        ang = .32
        grip = body(np.full_like(yh, ang), yh, False)
        lift = np.array((math.cos(ang), 0, math.sin(ang) * 1.2))
        grip = grip + lift * (5 + 10 * np.sin(math.pi * hp) ** .7)[:, None]
        m.sweep("handle", grip, np.tile(lift, (len(grip), 1)), webbing(38, 3, high), WEBBING)
        # Padded grip around the middle, and the patches its ends are sewn to
        held = (hp > .26) & (hp < .74)
        wrap = grip[held] - lift * 2.5
        m.sweep("grip", wrap, np.tile(lift, (len(wrap), 1)),
                [(-19, 0), (19, 0), (22, 3), (22, 6), (18, 9), (-18, 9), (-22, 6), (-22, 3)], PAD)
        for at in (yh[0] + 40, yh[-1] - 40):
            q, out = on_side([ang], [at], 2.5)
            axes = np.array([np.cross((0, 1, 0), out[0]), (0, 1, 0), out[0]])
            m.box("handle patch", q[0], (52, 34, 5), WEBBING, 1.4 if high else 0, axes)
            if high:
                sew_box(m, q[0] + out[0] * 2.5, 42, 25, axes[0], axes[1], out[0])
        if high:
            for off in (-15, 15):
                side = np.cross((0, 1, 0), lift / np.linalg.norm(lift))
                sew(m, wrap + lift * 9 + side * off, np.tile(lift, (len(wrap), 1)))
    return m


# ---------------------------------------------------------------- mast

GUY_RADIUS = 4000.0
LOW_PLATE, HIGH_PLATE, FEED = 4700.0, 8650.0, 9500.0
ROPE_BELOW = 1600.0         # ropes go on below the base so that they still reach the ground on a slope


STAKE_LEAN = math.tan(math.radians(30))     # guy stakes are driven at 60 degrees, facing away from the mast
RING = 95.0                                 # from the foot of the ropes to the ring of the stake


def mast(level):
    m = Mesh()
    n = (14, 8, 6, 4)[level]
    fine, rich = level < 2, level == 0
    unit = lambda v: np.asarray(v, float) / np.linalg.norm(v)

    def ring(name, centre, out, radius, thick, mat, count=14):
        out = unit(out)
        side = unit(np.cross(out, np.eye(3)[np.abs(out).argmin()]))
        a = np.linspace(0, 2 * math.pi, count + 1)[:, None]
        m.pipe(name, np.asarray(centre, float) + radius * (np.cos(a) * side + np.sin(a) * np.cross(out, side)), thick,
               5, mat, False)

    def nut(name, centre, out, radius, thick, mat=METAL):
        out = unit(out) * thick / 2
        m.tube(name, np.asarray(centre, float) - out, np.asarray(centre, float) + out, radius, radius, 6, mat)

    # Base plate, held by two stakes. A short tube is hinged on it by a yoke and clevis pin; the mast stands over it.
    flat = np.array([(1, 0, 0), (0, 0, -1), (0, 1, 0)])
    if fine:
        m.box("plate", (0, 5, 0), (254, 254, 10), METAL, 2.5, flat)
        m.box("yoke foot", (0, 13, 0), (92, 78, 8), METAL, 2 if rich else 0, flat)
        for x in (-29, 29):
            m.box("yoke ear", (x, 46, 0), (52, 60, 9), METAL, 2 if rich else 0,
                  np.array([(0, 0, -1), (0, 1, 0), (1, 0, 0)]))
        m.tube("clevis", (-46, 54, 0), (44, 54, 0), 8, 8, 8, METAL)
        m.tube("pivot", (0, 34, 0), (0, 128, 0), 21, 21, n, METAL)
        for sign in (-1, 1):
            m.tube("ground pin", (sign * 95, -60, sign * 95), (sign * 95, 24, sign * 95), 8, 8, 6, METAL)
            m.tube("ground pin head", (sign * 95, 24, sign * 95), (sign * 95, 38, sign * 95), 15, 14, 8, METAL)
        if rich:
            nut("clevis head", (-44, 54, 0), (1, 0, 0), 14, 9)
            ring("clevis ring", (40, 42, 0), (1, 0, .3), 13, 1.8, METAL, 10)
            for sign in (-1, 1):
                ring("plate hole", (sign * 95, 10, -sign * 95), (0, 1, 0), 11, 2.2, METAL, 10)
                for x in (-36, 36):
                    nut("yoke bolt", (x, 19, sign * 30), (0, 1, 0), 8, 7)

    # Ten sections, each with a swaged end over the next one
    joints = np.linspace(92, LOW_PLATE, 6).tolist() + np.linspace(LOW_PLATE, HIGH_PLATE, 6)[1:].tolist()
    if fine:
        for i, (a, b) in enumerate(zip(joints, joints[1:])):
            q = 25.5 if i < 5 else 21.0
            m.tube(f"section {i % 3}", (0, a, 0), (0, b, 0), q, q, n, TUBE, caps=False)
            if rich:
                m.pipe("joint", [(0, b + y, 0) for y in (-128, -118, -9, -3, 0)], [q, q + 3, q + 3, q + 2.2, q - 1], n,
                       TUBE, False)
            else:
                m.tube("joint", (0, b - 122, 0), (0, b, 0), q + 3, q + 3, n, TUBE)
        m.pipe("mast foot", [(0, y, 0) for y in (92, 94, 116, 120)], [22, 29, 29, 26], n, TUBE, False)
    else:
        low, high = (LOW_PLATE - 92) / 5, (HIGH_PLATE - LOW_PLATE) / 5
        m.tube("section", (0, 0, 0), (0, LOW_PLATE, 0), 26, 26, n, TUBE, caps=False, squash=low / LOW_PLATE)
        m.tube("section", (0, LOW_PLATE, 0), (0, HIGH_PLATE, 0), 22, 22, n, TUBE, caps=False,
               squash=high / (HIGH_PLATE - LOW_PLATE))

    # Insulating extension and feed cone assembly AS-3166/GRC
    m.tube("extension", (0, HIGH_PLATE, 0), (0, FEED + 30, 0), 18, 18, n, RUBBER, caps=False)
    k = max(n, 6)
    if rich:
        m.pipe("extension collar", [(0, HIGH_PLATE + y, 0) for y in (4, 8, 52, 58)], [20, 26, 26, 19], n, METAL, False)
        nut("extension nut", (0, FEED - 52, 0), (0, 1, 0), 27, 26)
    m.tube("feed", (0, FEED + 30, 0), (0, FEED + 200, 0), 36, 36, k, TUBE, caps=False)
    for up in (1, -1):
        at = lambda y: (0, FEED + 115 + up * y, 0)
        if rich:
            m.pipe("feed cone", [at(y) for y in (52, 60, 72, 116, 119, 130, 132)], [36, 43, 43, 74, 79, 79, 74], n, TUBE)
        else:
            m.tube("feed cone", at(60), at(132), 40, 78, k, TUBE)
    if fine:
        # Balun and its connector, taped against rain; the cap hangs on a chain
        head = FEED + 115
        m.tube("balun", (0, head, 30), (0, head, 78), 29, 29, 12 if rich else 8, METAL)
        m.tube("balun flange", (0, head, 76), (0, head, 82), 35, 35, 12 if rich else 8, METAL)
        if rich:
            for a in np.arange(4) * math.pi / 2 + .78:
                nut("balun screw", (29 * math.cos(a), head + 29 * math.sin(a), 83), (0, 0, 1), 4, 4)
            for x in (-39, 39):
                m.box("bracket", (x, head, 62), (6, 44, 64), METAL, 1.5)
            m.pipe("chain", [(39, head - 18, 88), (43, head - 44, 90), (41, head - 74, 84)], 1.5, 4, METAL)
            m.pipe("cap", [(41, head - 74, 84), (41, head - 78, 84), (41, head - 98, 84)], [8, 13, 13], 10, METAL)
            for y in (56, 174):
                ring("feed band", (0, FEED + y, 0), (0, 1, 0), 36.5, 2.4, METAL, 16)

    # Six elements 30 degrees off vertical, each of three tubes screwed together, with a taped tip
    long = (12000 - FEED - 262) / math.cos(math.pi / 6)
    for up in (1, -1):
        for i in range(3):
            az = math.radians(120 * i + (0 if up > 0 else 60))
            way = np.array((math.sin(az) / 2, up * math.cos(math.pi / 6), math.cos(az) / 2))
            start = np.array((math.sin(az) * 47, FEED + 115 + up * 122, math.cos(az) * 47))
            for j, q in enumerate((8.0, 6.4, 5.0)):
                a, b = start + way * long * j / 3, start + way * long * (j + 1) / 3
                m.tube("radial", a, b, q, q, (8, 5, 3, 3)[level], TUBE, caps=False)
                if rich and j:
                    m.pipe("ferrule", [a - way * 34, a - way * 30, a + way * 6, a + way * 10],
                           [q + 1.6, q + 3.6, q + 3.6, q], 8, METAL, False)
            if fine:
                m.pipe("socket", [start - way * 12, start + way * 42, start + way * 46], [14, 14, 9], 8 if rich else 6,
                       METAL)
            if rich:
                nut("socket nut", start + way * 32, way, 18, 15)
            if fine:
                tip = start + way * long
                m.pipe("tip", [tip - way * 46, tip - way * 42, tip, tip + way * 5, tip + way * 17, tip + way * 27,
                               tip + way * 31] if rich else [tip - way * 40, tip, tip + way * 28],
                       [5, 7.5, 7.5, 15, 17, 12, 4] if rich else [6, 14, 8], 8 if rich else 5, RUBBER)

    # Guy plates (blue below, red above), ropes with hooks in the same colour, snubbers for the tension
    for y, name, mat in ((LOW_PLATE, "plate low", INK), (HIGH_PLATE, "plate high", PAD)):
        m.tube(name, (0, y - 3, 0), (0, y + 3, 0), 78, 78, 24 if rich else max(n, 8), mat)
        if rich:
            m.pipe("plate collar", [(0, y + q, 0) for q in (-16, -14, 14, 16)], [26, 32, 32, 26], n, METAL, False)
        for i in range(4):
            az = math.radians(90 * i + 45)
            way = np.array((math.sin(az), 0, math.cos(az)))
            top, foot = way * 64 + (0, y, 0), way * GUY_RADIUS
            down = unit(foot - top)
            side = np.cross(way, (0, 1, 0))
            total = np.linalg.norm(foot - top)
            end = foot + (foot - top) * ROPE_BELOW / y
            if not fine:
                m.tube("rope", top, end, 4.5, 4.5, 3, WEBBING, caps=False, squash=.03)
                continue
            grip = foot - down * 980           # the snubber, in reach of someone standing
            tie = foot - down * RING
            m.tube("rope", top + down * 118, grip, 4.2, 4.2, 6 if rich else 4, WEBBING, caps=False, squash=.03)
            m.tube("rope", tie, end, 4.2, 4.2, 4, WEBBING, caps=False, squash=.03)
            for sign in (-1, 1):                # the rope runs down to the stake and back up
                m.pipe("rope", [grip + side * sign * 11, grip + down * 120 + side * sign * 9, tie + side * sign * 5],
                       4.2, 6 if rich else 3, WEBBING, False, .03)
            face = np.array([side, down, np.cross(side, down)])
            m.box("snubber", grip, (40, 84, 11), METAL, 3 if rich else 0, face)
            m.tube(f"hook sleeve {name[6:]}", top + down * 44, top + down * 122, 7.5, 7.5, 8 if rich else 5, mat)
            if rich:
                for q in (-24, 24):
                    m.pipe("snubber turn", [grip + side * a + down * (q + b) + face[2] * c for a, b, c in
                                            ((-22, 5, 0), (0, 0, 10), (22, -5, 0), (0, 0, -10), (-22, 5, 0))], 4, 4,
                           WEBBING, False, .3)
                hook = [top + down * 48, top + down * 26, top + down * 8 + side * 9, top - down * 10 + side * 5,
                        top - down * 12 - side * 7, top + down * 4 - side * 11]
                m.pipe("hook", spline(hook, 8), 3.2, 4, METAL)
                m.pipe("knot", [top + down * q for q in (112, 118, 132, 146, 152)], [4, 9, 11, 9, 4], 6, WEBBING, False)

    # Coaxial cable CG-1889C/U: slack loop and strain clamp at the top, taped to the mast every 5 feet
    if level < 3:
        head = FEED + 115
        top = [(0, head, 82), (0, head, 140), (3, head - 8, 186), (10, head - 45, 222), (17, head - 120, 240),
               (20, head - 230, 232), (12, head - 360, 200), (-8, head - 500, 140), (-10, HIGH_PLATE + 200, 100),
               (0, HIGH_PLATE + 90, 88), (0, HIGH_PLATE + 20, 88), (0, HIGH_PLATE - 50, 86), (2, HIGH_PLATE - 170, 50)]
        tapes = np.arange(HIGH_PLATE - 300, 400, -1500)
        path = [top[-1]]
        for a, b in zip(tapes, tapes[1:]):
            path += [(0, a, 31), (7 * math.sin(a), (a + b) / 2, 36 + 5 * math.sin(a * .7))]
        path += [(0, tapes[-1], 33), (3, 420, 38), (14, 230, 58), (42, 90, 98), (82, 26, 146), (120, 8, 196)]
        sides = (7, 5, 3)[level]
        m.pipe("cable", spline(top, (34, 14, 6)[level]), 6.2, sides, RUBBER, False, .3)
        if fine:
            bend = path[-6:]
            m.pipe("cable", spline(path[:-5], (22, 11)[level]), 6.2, sides, RUBBER, False, .08)
            m.pipe("cable", spline(bend, (16, 8)[level]), 6.2, sides, RUBBER, False, .3)
        else:
            m.pipe("cable", spline(path, 9), 6.2, sides, RUBBER, False, .06)
        if fine:
            m.pipe("connector", [(0, head, q) for q in (82, 84, 104, 106, 150)], [10, 15, 15, 13, 8.5], 10 if rich else 6,
                   RUBBER, False)
            for j, y in enumerate(tapes):
                q = 27 if y < LOW_PLATE else 23
                m.pipe("tape", [(0, y + v, 5) for v in (-25, -22, 19, 23)], [q + 4, q + 8, q + 8.5, q + 4], 12 if rich else 8,
                       RUBBER, False)
        if rich:
            y = HIGH_PLATE + 62
            m.box("clamp", (0, y, 88), (20, 52, 24), METAL, 3)
            m.pipe("clamp strap", [(0, y - 24, 80), (0, y - 40, 72), (0, HIGH_PLATE, 64)], 3, 5, METAL)
    if fine:
        # Spare cable, tied in three places, with the plug for the radio
        steps = 212 if rich else 60
        turns = np.linspace(.6, 2 * math.pi * 6.4, steps)
        q = 176 + 11 * np.sin(turns * .37 + 1) + 5 * np.sin(turns * 1.31)
        layer = turns / (2 * math.pi)
        coil = np.column_stack((284 + q * np.cos(turns), 7 + 11.5 * (layer % 3) + 5 * np.sin(turns * .5) ** 2,
                                262 + (q + 9 * np.floor(layer / 3)) * np.sin(turns)))
        last, way = coil[-1], unit(coil[-1] - coil[-2])
        lead = spline([last, last + way * 90 + (0, -6, 0), last + way * 190 + np.array((30, -last[1] + 7, 18))],
                      9 if rich else 4)
        coil = np.concatenate((coil, lead[1:]))
        m.pipe("coil", coil, 6.2, 6 if rich else 4, RUBBER, True, .04)
        way = unit(coil[-1] - coil[-2])
        way[1] = 0
        m.pipe("plug", [coil[-1] + way * q + (0, 5, 0) for q in (-14, 0, 2, 26, 28, 40)], [8, 9, 12.5, 12.5, 9, 9],
               10 if rich else 6, METAL)
        for a in (.9, 3.0, 5.1) if rich else ():
            u = np.array((math.cos(a), 0, math.sin(a)))
            hold = np.array((284, 23, 262)) + u * 180
            loop = np.linspace(0, 2 * math.pi, 13)[:, None]
            m.pipe("tie", hold + u * 30 * np.cos(loop) + np.array((0, 22.0, 0)) * np.sin(loop), 3.4, 5, RUBBER, False)
    return m


def stake(level):
    """Guy stake: y up the stake, z away from the mast. The origin is where the ropes meet the ground."""
    m = Mesh()
    rich = level == 0
    flat = np.array([(1, 0, 0), (0, 0, -1), (0, 1, 0)])
    m.box("stake", (0, -92, 0), (38, 7, 316), METAL, 1.2 if rich else 0, flat)
    m.box("stake head", (0, 70, 0), (62, 26, 13), METAL, 3 if rich else 0, flat)
    if rich:
        m.box("stake rib", (0, -92, 9), (7, 16, 312), METAL, 1.2, flat)
        # Sling through the stake to the ring that takes the loops of both ropes
        lean = 1 / math.hypot(1, STAKE_LEAN)
        steep = (math.atan2(LOW_PLATE, GUY_RADIUS) + math.atan2(HIGH_PLATE, GUY_RADIUS)) / 2
        w, z = -RING * math.cos(steep), RING * math.sin(steep)
        hold = np.array((0, (z + STAKE_LEAN * w) * lean, (w - STAKE_LEAN * z) * lean))
        for sign in (-1, 1):
            m.pipe("sling", spline([(sign * 4, 40, 9), (sign * 11, 40, -4), (sign * 10, 42, hold[2] * .5), hold], 8), 3.6,
                   6, WEBBING, False)
        m.pipe("sling grip", [hold * (1, 1, q) + np.array((0, (1 - q) * -3, 0)) for q in (.72, .70, .52, .50)],
               [5, 8, 8, 5], 8, METAL, False)
        a = np.linspace(0, 2 * math.pi, 19)
        m.pipe("anchor ring", hold + np.column_stack((19 * np.cos(a), 11 * np.sin(a), -15 * np.sin(a))), 3.4, 6, METAL,
               False)
    return m


# ---------------------------------------------------------------- UV layout

DENSITY = {"cloth wearer": .55, "end bottom": .6, "end top": .8, "sling": .8, "anchor": .7, "buckle": 1.2, "pad": .95,
           # mast
           "section": .62, "joint": 1.2, "mast foot": 1.0, "extension collar": 1.0, "extension": .35, "rope": .25,
           "cable": .3, "coil": .3, "radial": .45, "feed cone": 1.6, "feed": 2.2, "plate low end": 1.4, "plate high end": 1.4,
           "plate low": .55, "plate high": .55, "plate side": .35, "stake side": .6,
           "plate cap": .5, "plate under": .2, "plate": 1.1, "stake": .9, "yoke": 1.3, "tape": .9}


class Layout:
    def __init__(self, mesh, size):
        self.size, self.boxes = size, {}
        for _, uv, chart, _ in mesh.faces:
            lo, hi = self.boxes.get(chart, (np.full(2, np.inf), np.full(2, -np.inf)))
            self.boxes[chart] = (np.minimum(lo, uv.min(0)), np.maximum(hi, uv.max(0)))
        low, high = .001, 30.0
        while high - low > .002:
            middle = (low + high) / 2
            low, high = (middle, high) if self.pack(middle) else (low, middle)
        self.scale, self.places = low, self.pack(low)

    @staticmethod
    def density(chart):
        return next((d for start, d in DENSITY.items() if chart.startswith(start)), 1.0)

    def pack(self, scale):
        line, out = [(0, 0, self.size)], {}
        sizes = [(c, *(np.maximum(hi - lo, .5) * self.density(c) * scale)) for c, (lo, hi) in self.boxes.items()]
        for name, w, h in sorted(sizes, key=lambda c: -max(c[1:])):
            best = None
            for turned in (False, True):
                bw = math.ceil(h if turned else w) + 2 * PADDING
                bh = math.ceil(w if turned else h) + 2 * PADDING
                for i, (x, _, _) in enumerate(line):
                    if x + bw > self.size:
                        break
                    y, left, j = 0, bw, i
                    while left > 0:
                        y, left, j = max(y, line[j][1]), left - line[j][2], j + 1
                    if y + bh <= self.size and (best is None or (y + bh, x) < best[0]):
                        best = ((y + bh, x), x, y, bw, bh, turned)
            if best is None:
                return None
            _, x, y, bw, bh, turned = best
            out[name] = (x + PADDING, y + PADDING, turned)
            new = [(x, y + bh, bw)]
            for sx, sy, sw in line:
                if sx + sw <= x or sx >= x + bw:
                    new.append((sx, sy, sw))
                    continue
                if sx < x:
                    new.append((sx, sy, x - sx))
                if sx + sw > x + bw:
                    new.append((x + bw, sy, sx + sw - x - bw))
            line = sorted(new)
        return out

    def __call__(self, uv, chart):
        if chart not in self.boxes:         # only in a coarser LOD
            chart = next((c for c in self.boxes if c.startswith(chart)), next(iter(self.boxes)))
        lo, hi = self.boxes[chart]
        x, y, turned = self.places[chart]
        p = np.clip(uv, lo, hi) - lo
        if turned:
            p = np.column_stack(((hi - lo)[1] - p[:, 1], p[:, 0]))
        return (p * self.scale * self.density(chart) + (x, y)) / self.size


# ---------------------------------------------------------------- Blender objects

def blender_object(name, m, layout, materials, single=None, smooth_angle=55):
    pts = m.points()[:, [0, 2, 1]] / 1000
    faces = [f[0] for f in m.faces]
    # Swapping two axes turns left-handed Arma coordinates into Blender's and reverses the winding seen from outside
    me = bpy.data.meshes.new(name)
    dense = getattr(m, "dense", None)
    if dense:
        first, rows, cols = dense
        j, i = np.mgrid[:rows - 1, :cols - 1]
        a = first + j * cols + i
        quads = np.stack((a, a + 1, a + cols + 1, a + cols), -1).reshape(-1, 4)
        flat = np.concatenate([quads.ravel()] + [np.array(f) for f in faces]).astype("i4")
        sizes = np.concatenate((np.full(len(quads), 4), [len(f) for f in faces])).astype("i4")
        mats = np.concatenate((np.full(len(quads), CLOTH), [f[3] for f in m.faces])).astype("i4")
        me.vertices.add(len(pts))
        me.vertices.foreach_set("co", pts.astype("f4").ravel())
        me.loops.add(len(flat))
        me.loops.foreach_set("vertex_index", flat)
        me.polygons.add(len(sizes))
        me.polygons.foreach_set("loop_start", np.concatenate(([0], np.cumsum(sizes)[:-1])).astype("i4"))
        me.polygons.foreach_set("material_index", mats)
        me.update(calc_edges=True)
    else:
        me.from_pydata(pts.tolist(), [], faces)
    for mat in materials:
        me.materials.append(mat)
    if not dense:
        uv = me.uv_layers.new(name="UVMap") if layout else None
        for poly, (_, coords, chart, mat) in zip(me.polygons, m.faces):
            poly.material_index = mat if single is None else 0
            if layout:
                for li, c in zip(poly.loop_indices, layout(coords, chart)):
                    uv.data[li].uv = c
    bm = bmesh.new()
    bm.from_mesh(me)
    if not dense:
        bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=2e-6)
        bmesh.ops.triangulate(bm, faces=bm.faces, ngon_method="BEAUTY")
        dead = [f for f in bm.faces if f.calc_area() < 1e-10]
        bmesh.ops.delete(bm, geom=dead, context="FACES")
        for e in bm.edges:
            e.smooth = len(e.link_faces) == 2 and e.calc_face_angle(4) < math.radians(smooth_angle)
    for f in bm.faces:
        f.smooth = True
    bm.to_mesh(me)
    bm.free()
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    return ob


def material(name, colour, rough, metal=0.0, spots=.10, scale=30.0, wear=.0, weave=0.0, bright=None, soil=0.0):
    """Colour with stains, faded high spots and dirt in the hollows."""
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    nodes, links = mat.node_tree.nodes, mat.node_tree.links
    shader = nodes["Principled BSDF"]
    shader.inputs["Roughness"].default_value = rough
    shader.inputs["Metallic"].default_value = metal
    where = nodes.new("ShaderNodeTexCoord").outputs["Object"]

    def fbm(size, detail):
        n = nodes.new("ShaderNodeTexNoise")
        n.inputs["Scale"].default_value, n.inputs["Detail"].default_value = size, detail
        n.inputs["Roughness"].default_value = .62
        links.new(where, n.inputs["Vector"])
        return n.outputs[0]

    def ramp(source, low, high, a=0.0, b=1.0):
        n = nodes.new("ShaderNodeMapRange")
        n.inputs[1].default_value, n.inputs[2].default_value = low, high
        n.inputs[3].default_value, n.inputs[4].default_value = a, b
        links.new(source, n.inputs[0])
        return n.outputs[0]

    def mix(factor, a, b, mode="MIX"):
        n = nodes.new("ShaderNodeMix")
        n.data_type, n.blend_type = "RGBA", mode
        for socket, value in ((n.inputs[0], factor), (n.inputs[6], a), (n.inputs[7], b)):
            if isinstance(value, (tuple, float)):
                socket.default_value = value if isinstance(value, float) else (*value, 1)
            else:
                links.new(value, socket)
        return n.outputs[2]

    colour = np.array(colour)
    base = mix(ramp(fbm(scale * .16, 6), .32, .68), tuple(colour * (1 - spots * 1.5)), tuple(colour * (1 + spots)))
    base = mix(ramp(fbm(scale * 2.2, 8), .35, .7, 0.0, .5), base, tuple(colour * (1 - spots * 2.2)))
    base = mix(ramp(fbm(scale * 9, 4), .3, .7, 0.0, .35), base, tuple(colour * (1 + spots * 1.8)))
    if weave:
        wave = nodes.new("ShaderNodeTexNoise")
        wave.inputs["Scale"].default_value, wave.inputs["Detail"].default_value = 900, 1
        links.new(where, wave.inputs["Vector"])
        base = mix(ramp(wave.outputs[0], .35, .65, 0.0, weave), base, tuple(colour * .62))
    if wear:
        bump = nodes.new("ShaderNodeNewGeometry").outputs["Pointiness"]
        edge = ramp(bump, .505, .56)
        worn = nodes.new("ShaderNodeMath")
        worn.operation = "MULTIPLY"
        links.new(edge, worn.inputs[0])
        links.new(ramp(fbm(scale * 1.4, 6), .35, .6, .15, wear), worn.inputs[1])
        base = mix(worn.outputs[0], base, bright or tuple(np.minimum(colour * 1.75 + .02, 1)))
        base = mix(ramp(bump, .495, .44, 0.0, .55), base, tuple(colour * .38 + np.array((.012, .009, .006))))
    if soil:
        # Dried mud, mostly on the lower end it is put down on
        split = nodes.new("ShaderNodeSeparateXYZ")
        links.new(where, split.inputs[0])
        both = nodes.new("ShaderNodeMath")
        both.operation = "MULTIPLY"
        links.new(ramp(split.outputs[2], .10, -.25, .12, 1.0), both.inputs[0])
        links.new(ramp(fbm(9, 9), .42, .68, 0.0, soil), both.inputs[1])
        base = mix(both.outputs[0], base, (.150, .118, .072))
    links.new(base, shader.inputs["Base Color"])
    links.new(ramp(fbm(scale * 1.7, 5), .3, .7, max(rough - .08, 0), min(rough + .08, 1)), shader.inputs["Roughness"])
    return mat


def bag_materials():
    od = (.098, .091, .042)          # linear olive drab nylon, matched to the photographed bag
    return [material("Nylon cloth", od, .74, spots=.14, scale=22, wear=.22, weave=.35, soil=.75),
            material("Webbing", (.043, .047, .023), .84, spots=.14, scale=40, wear=.35, weave=.6, soil=.5),
            material("Blackened brass", (.018, .018, .017), .42, .75, spots=.25, scale=60, wear=.9,
                     bright=(.22, .17, .08)),
            material("Shoulder pad", (.072, .071, .036), .82, spots=.13, scale=34, wear=.35, weave=.45),
            material("Thread", (.135, .125, .066), .7, spots=.1),
            material("Label", (.215, .205, .125), .8, spots=.1, weave=.3, soil=.4),
            material("Eyelet hole", (.006, .006, .005), .9)]


def mast_materials():
    return [material("Unused cloth", (.06, .06, .03), .8),
            material("Guy rope", (.105, .102, .062), .88, spots=.2, scale=60),
            material("Zinc and paint", (.088, .088, .074), .56, .35, spots=.22, scale=20),
            material("Red plate", (.30, .022, .016), .5, spots=.16, scale=14),
            material("Olive paint", (.064, .072, .034), .66, spots=.12, scale=7),
            material("Black jacket", (.012, .012, .012), .55, spots=.2, scale=25),
            material("Blue plate", (.018, .055, .22), .5, spots=.16, scale=14)]


# ---------------------------------------------------------------- baking

def emission(kind):
    undo = []
    for mat in bpy.data.materials:
        if not mat.node_tree or "Principled BSDF" not in mat.node_tree.nodes:
            continue
        nodes, links = mat.node_tree.nodes, mat.node_tree.links
        shader = nodes["Principled BSDF"]
        out = next(n for n in nodes if n.type == "OUTPUT_MATERIAL")
        light = nodes.new("ShaderNodeEmission")
        made = [light]

        def feed(socket, target):
            if socket.links:
                links.new(socket.links[0].from_socket, target)
            else:
                target.default_value = socket.default_value
        if kind == "colour":
            feed(shader.inputs["Base Color"], light.inputs["Color"])
        else:
            both = nodes.new("ShaderNodeCombineColor")
            made.append(both)
            feed(shader.inputs["Roughness"], both.inputs[0])
            feed(shader.inputs["Metallic"], both.inputs[1])
            links.new(both.outputs[0], light.inputs["Color"])
        links.new(light.outputs[0], out.inputs["Surface"])
        undo.append((mat, shader, out, made))

    def restore():
        for mat, shader, out, made in undo:
            mat.node_tree.links.new(shader.outputs[0], out.inputs["Surface"])
            for node in made:
                mat.node_tree.nodes.remove(node)
    return restore


def bake(low, source, size):
    """From the detailed mesh, or from the object's own materials when source is None."""
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.cycles.use_denoising = False
    scene.render.threads_mode = "FIXED"
    scene.render.threads = max(1, (os.cpu_count() or 4) - 2)
    bpy.ops.object.select_all(action="DESELECT")
    if source:
        source.select_set(True)
    low.select_set(True)
    bpy.context.view_layer.objects.active = low
    result = {}
    for kind, samples in (("colour", 12), ("surface", 8), ("normal", 12), ("ao", 48)):
        if not source and kind in ("normal", "ao"):
            result[kind] = np.ones((size, size, 3), "f4") * ((.5, .5, 1) if kind == "normal" else 1)
            continue
        image = bpy.data.images.new(kind, size, size, float_buffer=True)
        image.colorspace_settings.name = "Non-Color"
        for mat in {slot.material for slot in low.material_slots}:
            node = mat.node_tree.nodes.get("Bake") or mat.node_tree.nodes.new("ShaderNodeTexImage")
            node.name, node.image = "Bake", image
            mat.node_tree.nodes.active = node
        restore = emission(kind) if kind in ("colour", "surface") else None
        scene.cycles.samples = samples
        options = {"normal_space": "TANGENT", "normal_g": "POS_Y"} if kind == "normal" else {}
        if source:
            options.update(use_selected_to_active=True, cage_extrusion=.010, max_ray_distance=.03)
        bpy.ops.object.bake(type={"normal": "NORMAL", "ao": "AO"}.get(kind, "EMIT"), margin=12, margin_type="EXTEND",
                            use_clear=True, **options)
        if restore:
            restore()
        px = np.empty(len(image.pixels), "f4")
        image.pixels.foreach_get(px)
        result[kind] = px.reshape(size, size, 4)[::-1, :, :3].copy()
        bpy.data.images.remove(image)
        print("baked", kind, flush=True)
    return result


# ---------------------------------------------------------------- textures

LABEL = ("ANTENNA GROUP", "OE-254/GRC", "NSN 5985-01-063-1574")
SMALL_LABEL = ("BAG, TRANSIT", "OE-254/GRC", "SEE TM 11-5985-357-13")


def printed(text):
    """Coverage of centred lines of text, 384 x 1024."""
    scene = bpy.data.scenes.new("Stencil")
    curve = bpy.data.curves.new("Stencil", "FONT")
    curve.body = "\n".join(text)
    curve.align_x, curve.align_y, curve.size, curve.space_line = "CENTER", "CENTER", 1, .95
    ob = bpy.data.objects.new("Stencil", curve)
    scene.collection.objects.link(ob)
    camera = bpy.data.objects.new("Stencil camera", bpy.data.cameras.new("Stencil camera"))
    camera.data.type, camera.data.ortho_scale = "ORTHO", 14
    camera.location.z = 5
    scene.collection.objects.link(camera)
    scene.camera = camera
    scene.render.engine = "BLENDER_WORKBENCH"
    scene.display.shading.light, scene.display.shading.color_type = "FLAT", "SINGLE"
    scene.display.shading.single_color = (1, 1, 1)
    scene.render.film_transparent = True
    scene.render.resolution_x, scene.render.resolution_y = 1024, 384
    with tempfile.TemporaryDirectory() as folder:
        scene.render.filepath = str(Path(folder) / "text.png")
        bpy.ops.render.render(write_still=True, scene=scene.name)
        image = bpy.data.images.load(scene.render.filepath)
        ink = np.array(image.pixels[:], "f4").reshape(384, 1024, 4)[::-1, :, 3]
        bpy.data.images.remove(image)
    bpy.data.scenes.remove(scene)
    return ink


def fill_hidden(maps, layout, size):
    """Cloth and straps under buckles and strap ends bake black. The distant models show those places, so fill them
    from their surroundings."""
    hidden = np.zeros((size, size), bool)
    for chart in layout.boxes:
        if chart.startswith(("cloth", "strap", "end")):
            lo, hi = layout.boxes[chart]
            x, y, turned = layout.places[chart]
            w, h = ((hi - lo)[::-1] if turned else hi - lo) * layout.scale * layout.density(chart)
            part = slice(max(int(size - y - h) - 2, 0), int(size - y) + 2), slice(max(int(x) - 2, 0), int(x + w) + 2)
            hidden[part] = (maps["ao"][part][..., 0] < .30) | (maps["colour"][part].sum(2) < .02)
    grown = hidden.copy()
    for shift in range(1, 4):
        for axis in (0, 1):
            grown |= np.roll(hidden, shift, axis) | np.roll(hidden, -shift, axis)
    used = maps["colour"].sum(2) >= .02
    grown &= used | hidden
    for kind, data in maps.items():
        # Weighted averages of ever larger blocks; each hole takes the finest one that has something in it
        total = np.concatenate((data * (used & ~grown)[..., None], (used & ~grown)[..., None]), 2).astype("f4")
        left, out = grown.copy(), data.copy()
        block = 1
        while left.any() and block < size // 4:
            block *= 2
            total = total.reshape(size // block, 2, size // block, 2, -1).sum((1, 3))
            j, i = np.nonzero(left)
            cell = total[j // block, i // block]
            good = cell[:, -1] > .15 * block * block
            out[j[good], i[good]] = cell[good, :-1] / cell[good, -1:]
            left[j[good], i[good]] = False
        maps[kind] = out
    print("filled %.1f%% of the texture" % (100 * grown.mean()))


def stencil(colour, layout, size, text, where, wide, tall, strength):
    """Print text on the outside of the bag. `where`: mm from the middle of the back, height."""
    ink = printed(text)
    # Millimetres on the cloth chart: the text reads across the bag
    a = np.linspace(-math.pi / 2, math.pi / 2, 400)
    middle = np.hypot(*np.diff(np.array(outline(a)), axis=1)).sum()
    middle, y = middle + where[0], where[1]
    gx, gy = np.meshgrid(np.linspace(0, 1, 1400), np.linspace(0, 1, 560))
    # u grows with the angle, which runs from left to right for someone looking at the bag from behind
    mm = np.stack((middle + (gx - .5) * wide, y + (.5 - gy) * tall), -1).reshape(-1, 2)
    uv = layout(mm, "cloth back") * size
    px = np.clip(uv.astype(int), 0, size - 1)
    value = ink[(gy * 383).astype(int), (gx * 1023).astype(int)].ravel()
    mask = np.zeros((size, size))
    np.maximum.at(mask, (size - 1 - px[:, 1], px[:, 0]), value)
    speckle = np.random.default_rng(3).normal(size=(size // 8 + 1, size // 8 + 1))
    speckle = np.kron(speckle, np.ones((8, 8)))[:size, :size] + np.random.default_rng(4).normal(size=(size, size)) * .8
    mask *= np.clip(strength + .17 * speckle, 0, .92)
    return colour * (1 - mask[..., None]) + np.array((.011, .011, .010)) * mask[..., None]


class Paint:
    """Paints wear and relief on the charts of the mast, in millimetres. Charts are shared by equal parts."""
    BARE = np.array((.235, .225, .20))
    COPPER = np.array((.27, .115, .055))
    DIRT = np.array((.135, .108, .068))

    def __init__(self, maps, layout, size):
        self.maps, self.layout, self.size = maps, layout, size
        self.height = np.zeros((size, size), "f4")
        self.slope = np.zeros((size, size), "f4")
        self.pick = np.random.default_rng(5)

    def charts(self, start):
        return [c for c in self.layout.boxes if c.startswith(start)]

    def open(self, chart):
        """Pixels of a chart with their position on it in mm (u around or across, v along)."""
        lo, hi = self.layout.boxes[chart]
        x, y, turned = self.layout.places[chart]
        k = self.layout.scale * self.layout.density(chart)
        self.w, self.h = hi - lo
        w, h = ((hi - lo)[::-1] if turned else hi - lo) * k
        edge = PADDING - 1
        i = np.arange(max(int(x) - edge, 0), min(int(x + w) + edge + 1, self.size))
        j = np.arange(max(int(y) - edge, 0), min(int(y + h) + edge + 1, self.size))
        a, b = np.meshgrid(np.clip((i + .5 - x) / k, 0, w / k), np.clip((j + .5 - y) / k, 0, h / k))
        self.at = (self.size - 1 - j)[:, None], i[None, :]
        self.u, self.v = (b, self.h - a) if turned else (a, b)
        self.slope[self.at] = k
        return self

    def grain(self, size_u, size_v, octaves=3):
        out, total = 0, 0
        for o in range(octaves):
            table = self.pick.normal(size=(64, 64))
            x, y = self.u / size_u * 2 ** o + 7.3, self.v / size_v * 2 ** o + 3.1
            i, j = np.floor(x).astype(int), np.floor(y).astype(int)
            fx, fy = x - i, y - j
            fx, fy = fx * fx * (3 - 2 * fx), fy * fy * (3 - 2 * fy)
            g = lambda a, b: table[(j + b) % 64, (i + a) % 64]
            out = out + ((g(0, 0) * (1 - fx) + g(1, 0) * fx) * (1 - fy) + (g(0, 1) * (1 - fx) + g(1, 1) * fx) * fy) / 1.6 ** o
            total += 1 / 1.6 ** o
        return out / total * 1.5

    def cover(self, mask, colour, rough=None, metal=None, height=0.0):
        mask = np.clip(mask, 0, 1)
        old = self.maps["colour"][self.at]
        self.maps["colour"][self.at] = old * (1 - mask[..., None]) + np.asarray(colour) * mask[..., None]
        surface = self.maps["surface"][self.at]
        for i, value in enumerate((rough, metal)):
            if value is not None:
                surface[..., i] = surface[..., i] * (1 - mask) + value * mask
        self.maps["surface"][self.at] = surface
        self.height[self.at] += height * mask

    def shade(self, factor):
        self.maps["colour"][self.at] *= np.clip(factor, 0, 3)[..., None]

    def relief(self, height):
        self.height[self.at] += height

    def scratches(self, count, colour, longest, lean=.12):
        mask = np.zeros(self.u.shape)
        for _ in range(count):
            u0, v0 = self.pick.uniform(0, self.w), self.pick.uniform(0, self.h)
            a = self.pick.normal(0, lean) if self.pick.random() < .8 else self.pick.uniform(-1.5, 1.5)
            du, dv = self.u - u0, self.v - v0
            along = du * math.sin(a) + dv * math.cos(a)
            across = du * math.cos(a) - dv * math.sin(a) + 1.2 * np.sin(along / 23 + v0)
            half = self.pick.uniform(.15, .5) * longest
            mask = np.maximum(mask, np.exp(-(across / self.pick.uniform(.35, .8)) ** 2) * (np.abs(along) < half)
                              * self.pick.uniform(.35, .95))
        mask *= self.grain(6, 18) > -.35
        self.cover(mask, colour, .42, .7, -.12)

    def text(self, lines, u, v, wide, upright, colour, strength=.8):
        ink = printed(lines)
        a, b = (self.u - u, self.v - v) if not upright else (self.v - v, -(self.u - u))
        x, y = (a / wide + .5) * 1023, (.5 - b / (wide * .375)) * 383
        inside = (x >= 0) & (x <= 1022) & (y >= 0) & (y <= 382)
        i, j = np.clip(x, 0, 1022).astype(int), np.clip(y, 0, 382).astype(int)
        self.cover(ink[j, i] * inside * np.clip(strength + .25 * self.grain(5, 5), 0, 1), colour, .7, 0.0)

    def normal(self):
        rows, cols = np.gradient(self.height)
        x, y = -cols * self.slope, rows * self.slope
        out = np.stack((x, y, np.ones_like(x)), 2)
        return out / np.linalg.norm(out, axis=2, keepdims=True) * .5 + .5


def paint_mast(maps, layout, size):
    p = Paint(maps, layout, size)
    marks = {"section 0": ("AB-1244/GRC",), "section 1": ("MAST SECTION",), "section 2": ("OE-254/GRC",)}
    for chart in p.charts("section"):
        p.open(chart)
        p.shade(1 + .20 * p.grain(60, 210) + .10 * p.grain(9, 26))
        # Paint faded along one side, dirt in runs
        p.cover(np.clip(.22 + .30 * p.grain(70, 500, 2), 0, .5), (.120, .122, .072), .74)
        p.cover(np.clip(p.grain(11, 260) - .55, 0, .7) * .8, p.DIRT, .85, 0.0)
        p.text(marks.get(chart, LABEL[1:2]), p.w * .5, p.h * .56, 330, True, (.012, .012, .011), .78)
        ends = np.minimum(p.v, 40 + np.abs(p.h - p.v))
        p.cover((p.grain(9, 14) + 2.0 * np.exp(-ends / 20) > 2.0) * .85, p.BARE, .38, .8, -.10)
        p.cover((p.grain(8, 20) > 2.05) * .8, p.BARE, .40, .8, -.10)
        p.scratches(20, p.BARE, 150)
        p.relief(.035 * p.grain(4, 4, 2))
    for chart in p.charts("joint") + p.charts("mast foot"):
        p.open(chart)
        p.shade(1 + .22 * p.grain(18, 24))
        rim = np.minimum(p.v, p.h - p.v)
        p.cover((p.grain(7, 7) + 2.3 * np.exp(-rim / 4) > 1.9) * .85, p.BARE, .34, .85, -.10)
        p.cover(np.exp(-((p.v - p.h * .16) / 2.2) ** 2) * .7, (.02, .02, .014), .9)
        for u in (.25, .75):                    # dimples that hold the liner
            d = np.hypot(p.u - p.w * u, p.v - p.h * .5)
            p.cover(np.exp(-(d / 5) ** 2) * .6, (.02, .02, .014), .9, None, -.9)
        p.scratches(7, p.BARE, 45, .5)
    for chart in p.charts("radial"):
        p.open(chart)
        p.shade(1 + .18 * p.grain(20, 90))
        ends = np.minimum(p.v, p.h - p.v)
        p.cover((p.grain(6, 16) + 2.1 * np.exp(-ends / 18) > 1.95) * .85, p.COPPER, .36, .85, -.08)
        p.scratches(10, p.COPPER, 110)
    for chart in ("feed", *p.charts("feed cone")):
        if chart not in layout.boxes:
            continue
        p.open(chart)
        p.shade(1 + .2 * p.grain(24, 24))
        p.cover(np.clip(p.grain(8, 40) - .5, 0, .6), p.DIRT, .85)
        rim = np.minimum(p.v, p.h - p.v)
        p.cover((p.grain(6, 6) + 2.1 * np.exp(-rim / 3) > 1.95) * .8, p.BARE, .36, .8, -.12)
        p.scratches(7, p.BARE, 40, 1.0)
    p.open("feed")
    x, y = p.u - p.w * .75, p.v - p.h * .5          # name plate, on the side away from the balun
    inside = (np.abs(x) < 33) & (np.abs(y) < 19)
    p.cover(inside * .95, (.030, .030, .027), .5, .3, .5)
    p.cover(inside * ((np.abs(x) > 31) | (np.abs(y) > 17)) * .8, (.30, .30, .27), .45, .6)
    p.text(("ANTENNA", "AS-3166/GRC", "30-88 MHz"), p.w * .75, p.h * .5, 88, False, (.42, .42, .38), .95)
    for start in ("plate low", "plate high"):
        for chart in p.charts(start):
            p.open(chart)
            if chart.endswith("end"):
                x, y = p.u - p.w / 2, p.v - p.h / 2
                d = np.hypot(x, y)
                p.shade(1 + .18 * p.grain(25, 25))
                p.cover((p.grain(7, 7) + 2.2 * np.exp(-np.clip(78 - d, 0, None) / 3) > 1.95) * .85, p.BARE, .4, .8, -.10)
                for i in range(4):
                    a = math.pi / 2 * i + math.pi / 4
                    e = np.hypot(x - 64 * math.cos(a), y - 64 * math.sin(a))
                    p.cover((e < 10) * (p.grain(5, 5) > -.5) * .9, p.BARE, .35, .85)
                    p.cover(e < 6.5, (.004, .004, .004), .95, 0.0)
                p.scratches(9, p.BARE, 45, 1.2)
    steel = [c for c in layout.boxes if c.startswith(("plate", "yoke", "stake", "ground pin", "clevis", "pivot", "snubber",
                                                      "balun", "clamp", "bracket"))
             and not c.startswith(("plate low", "plate high", "snubber turn"))]
    for chart in steel:
        p.open(chart)
        p.shade(1 + .25 * p.grain(22, 22))
        rim = np.minimum(np.minimum(p.u, p.w - p.u), np.minimum(p.v, p.h - p.v))
        p.cover((p.grain(8, 8) + 1.9 * np.exp(-rim / 2.5) > 1.8) * .8, p.BARE, .36, .85)
        p.cover(np.clip(p.grain(17, 17) - .55, 0, .5), (.115, .060, .028), .85, .1)
        p.scratches(int(min(40, p.w * p.h / 900)) + 3, p.BARE, 45, 1.5)
        if chart == "stake" or chart.startswith("stake side"):
            continue
        p.relief(.05 * p.grain(5, 5, 2))
    p.open("plate")
    p.cover(np.clip(p.grain(60, 60) + .35, 0, .8) * .85, p.DIRT, .92, 0.0)
    for chart in p.charts("tape"):
        p.open(chart)
        lap = (p.v + p.u * .06) % 17
        p.relief(.5 * np.clip(lap / 3, 0, 1))
        p.shade(1 + .35 * p.grain(14, 9))
    for chart in p.charts("rope") + p.charts("sling") + p.charts("knot"):
        p.open(chart)
        p.shade(1 + .3 * p.grain(8, 12))
    for chart in p.charts("cable") + p.charts("coil"):
        p.open(chart)
        p.cover(np.clip(p.grain(20, 25) - .1, 0, .45), (.055, .048, .034), .75)
    return p.normal()


def textures(maps, normal=True):
    colour = np.clip(maps["colour"], 0, 1)
    rough, metal = (np.clip(maps["surface"][..., i:i + 1], 0, 1) for i in (0, 1))
    ao = np.clip(maps["ao"][..., :1], 0, 1)
    n = maps["normal"] * 2 - 1
    n /= np.maximum(np.linalg.norm(n, axis=2, keepdims=True), 1e-6)
    smooth = 1 - rough
    base = colour * (1 - .3 * metal) * (.55 + .45 * ao)
    srgb = np.where(base <= .0031308, base * 12.92, 1.055 * np.maximum(base, 1e-6) ** (1 / 2.4) - .055)
    specular = np.clip((.05 + .55 * metal * smooth + .28 * smooth ** 2) * (.4 + .6 * ao), 0, 1)
    gloss = np.clip(.10 + .72 * smooth, 0, 1)
    one = np.ones_like(ao)
    out = {"co": srgb, "smdi": np.concatenate((one, specular, gloss), 2)}
    if normal:
        out.update({"nohq": n * .5 + .5, "as": np.concatenate((one, ao, one), 2)})
    return out


def save_png(path, data):
    data = np.round(np.clip(data, 0, 1) * 255).astype("u1")
    h, w, c = data.shape

    def chunk(tag, body):
        return struct.pack(">I", len(body)) + tag + body + struct.pack(">I", zlib.crc32(tag + body))
    rows = b"".join(b"\0" + row.tobytes() for row in data)
    path.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, {3: 2, 4: 6}[c], 0, 0, 0))
                     + chunk(b"IDAT", zlib.compress(rows, 6)) + chunk(b"IEND", b""))


def add_swizzle(data):
    """Tag a DXT5 normal map stored as A = 1 - x, R = 0 the way TexConvert does, hemtt leaves the tag out."""
    at = data.index(b"GGATSFFO")
    offsets = struct.unpack_from("<16I", data, at + 12)
    tag = b"GGATZIWS" + struct.pack("<I", 4) + bytes((5, 4, 2, 3))
    moved = struct.pack("<16I", *(o + len(tag) if o else 0 for o in offsets))
    return data[:at] + tag + data[at:at + 12] + moved + data[at + 76:]


def save_textures(name, maps, work, normal=True, skip=()):
    for kind, data in textures(maps, normal).items():
        if kind in skip:
            continue
        if kind in ("smdi", "as") and len(data) > 1024:
            # Shine and shading are soft: half the size is enough and takes a quarter of the memory
            h, w, c = data.shape
            data = data.reshape(h // 2, 2, w // 2, 2, c).mean((1, 3))
        png = work / f"{name}_{kind}.png"
        save_png(png, data)
        source = png
        if kind == "nohq":
            source = work / f"{name}_swizzled.png"
            x, y, z = (data[..., i:i + 1] for i in range(3))
            save_png(source, np.concatenate((np.zeros_like(x), y, z, 1 - x), 2))
        to_paa(source, ADDON / f"{name}_{kind}.paa", work, kind == "nohq")


def to_paa(source, target, work, swizzled=False):
    paa = work / target.name
    paa.unlink(missing_ok=True)
    subprocess.run([os.environ.get("HEMTT", "hemtt"), "utils", "paa", "convert", source, paa], check=True,
                   stdout=subprocess.DEVNULL)
    packed = paa.read_bytes()
    target.write_bytes(add_swizzle(packed) if swizzled else packed)


# ---------------------------------------------------------------- P3D

class Lod:
    def __init__(self, resolution, **properties):
        self.resolution, self.properties = resolution, properties
        self.points, self.normals, self.faces, self.sharp, self.groups, self.mass = [], [], [], [], {}, None

    def write(self, put, raw):
        put("4s6I", b"P3DM", 28, 256, len(self.points), len(self.normals), len(self.faces), 0)
        for p in self.points:
            put("3fI", *p, 0)
        for n in self.normals:
            put("3f", *n)
        for corners, texture, mat in self.faces:
            put("I", len(corners))
            for c in corners:
                put("2I2f", *c)
            raw(bytes(16 * (4 - len(corners))))
            put("I", 0)
            raw(texture.encode() + b"\0" + mat.encode() + b"\0")
        raw(b"TAGG")

        def tag(name, body):
            raw(b"\1" + name.encode() + b"\0")
            put("I", len(body))
            raw(body)
        if self.sharp:
            tag("#SharpEdges#", b"".join(struct.pack("<2I", *e) for e in self.sharp))
        for name, chosen in self.groups.items():
            faces = bytes(int(all(c[0] in chosen for c in f[0])) for f in self.faces)
            tag(name, bytes(int(i in chosen) for i in range(len(self.points))) + faces)
        if self.mass:
            tag("#Mass#", struct.pack(f"<{len(self.points)}f", *[self.mass / len(self.points)] * len(self.points)))
        for key, value in self.properties.items():
            tag("#Property#", key.encode().ljust(64, b"\0") + str(value).encode().ljust(64, b"\0"))
        tag("#EndOfFile#", b"")
        put("f", self.resolution)

    def whole(self, *names):
        for name in names:
            self.groups[name] = set(range(len(self.points)))
        return self

    def check_closed(self):
        count = {}
        for f in self.faces:
            ids = [c[0] for c in f[0]]
            for a, b in zip(ids, ids[1:] + ids[:1]):
                count[a, b] = count.get((a, b), 0) + 1
        assert all(n == 1 and count.get((b, a)) == 1 for (a, b), n in count.items()), "volume is not closed"
        return self


def visual_lod(ob, resolution, name=None, **properties):
    lod, me = Lod(resolution, autocenter=0, **properties), ob.data
    lod.points = [(v.co.x, v.co.z, v.co.y) for v in me.vertices]
    seen, uv = {}, me.uv_layers.active.data if me.uv_layers else None
    for poly in me.polygons:
        corners = []
        for li in poly.loop_indices:
            n = me.corner_normals[li].vector
            key = (round(-n.x, 5), round(-n.z, 5), round(-n.y, 5))       # stored pointing inwards
            seen.setdefault(key, len(seen))
            u, v = uv[li].uv if uv else (0, 0)
            corners.append((me.loops[li].vertex_index, seen[key], u, 1 - v))
        paths = (f"{GAME_PATH}{name}_co.paa", f"{GAME_PATH}{name}.rvmat") if name else ("", "")
        lod.faces.append((corners, *paths))
    lod.normals = list(seen)
    sharp = me.attributes.get("sharp_edge")
    lod.sharp = [tuple(e.vertices) for e, s in zip(me.edges, sharp.data) if s.value] if sharp else []
    return lod


def box_lod(resolution, boxes, mass=None, material_path="", **properties):
    """Convex boxes [(low, high)] in metres, one component each."""
    lod = Lod(resolution, autocenter=0, **properties)
    lod.normals = [(-1, 0, 0), (1, 0, 0), (0, -1, 0), (0, 1, 0), (0, 0, -1), (0, 0, 1)]
    for i, (lo, hi) in enumerate(boxes):
        first = len(lod.points)
        for z in (0, 1):
            for x, y in ((0, 0), (1, 0), (1, 1), (0, 1)):
                lod.points.append(tuple((lo, hi)[pick][axis] for axis, pick in enumerate((x, y, z))))
        for ids, normal in (((0, 1, 2, 3), 5), ((7, 6, 5, 4), 4), ((4, 5, 1, 0), 3), ((3, 2, 6, 7), 2),
                            ((5, 6, 2, 1), 0), ((0, 3, 7, 4), 1)):
            lod.faces.append(([(first + j, normal, 0.0, 0.0) for j in ids], "", material_path))
        lod.groups[f"Component{i + 1:02d}"] = set(range(first, first + 8))
    lod.mass = mass
    return lod


def memory_lod(points):
    lod = Lod(1e15)
    for i, (name, p) in enumerate(points.items()):
        lod.points.append(p)
        lod.groups[name] = {i}
    return lod


def shadow_lod(resolution, m):
    """Closed parts without texture."""
    ob = blender_object("shadow", m, None, [])
    for e in ob.data.edges:
        e.use_edge_sharp = True
    lod = visual_lod(ob, resolution).check_closed()
    bpy.data.objects.remove(ob)
    return lod


def save_p3d(path, lods):
    out = bytearray()

    def put(fmt, *values):
        out.extend(struct.pack("<" + fmt, *values))
    put("4s2I", b"MLOD", 257, len(lods))
    for lod in lods:
        lod.write(put, out.extend)
    path.write_bytes(out)
    print(path.name, len(out) // 1024, "KiB", len(lods), "LODs")


# ---------------------------------------------------------------- renders

def show(ob, name, folder, normal=True):
    """Give the object the exported textures, so that renders show what the game gets."""
    mat = bpy.data.materials.new(name + " game")
    mat.use_nodes = True
    nodes, links = mat.node_tree.nodes, mat.node_tree.links
    shader = nodes["Principled BSDF"]

    def image(kind):
        node = nodes.new("ShaderNodeTexImage")
        node.image = bpy.data.images.load(str(folder / f"{name}_{kind}.png"))
        if kind != "co":
            node.image.colorspace_settings.name = "Non-Color"
        node.image.pack()
        return node.outputs[0]
    links.new(image("co"), shader.inputs["Base Color"])
    split = nodes.new("ShaderNodeSeparateColor")
    links.new(image("smdi"), split.inputs[0])
    invert = nodes.new("ShaderNodeMath")
    invert.operation = "SUBTRACT"
    invert.inputs[0].default_value = 1
    links.new(split.outputs[2], invert.inputs[1])
    links.new(invert.outputs[0], shader.inputs["Roughness"])
    if normal:
        bump = nodes.new("ShaderNodeNormalMap")
        links.new(image("nohq"), bump.inputs["Color"])
        links.new(bump.outputs[0], shader.inputs["Normal"])
    ob.data.materials.clear()
    ob.data.materials.append(mat)
    ob.data.polygons.foreach_set("material_index", [0] * len(ob.data.polygons))


def render(path, target, eye, lens=60, size=(1000, 1000), transparent=False, samples=48):
    from mathutils import Vector
    scene = bpy.context.scene
    made = []
    for energy, where, radius in ((90, (2.2, 3.0, 2.6), 1.6), (38, (-3.0, 2.2, 1.0), 2.2), (60, (0, -2.5, 3.0), 1.2)):
        light = bpy.data.lights.new("Light", "AREA")
        light.energy, light.size = energy, radius
        ob = bpy.data.objects.new("Light", light)
        ob.location = Vector(target) + Vector(where)
        ob.rotation_euler = (Vector(target) - ob.location).to_track_quat("-Z", "Y").to_euler()
        scene.collection.objects.link(ob)
        made.append(ob)
    camera = bpy.data.objects.new("Camera", bpy.data.cameras.new("Camera"))
    camera.data.lens, camera.data.clip_end = lens, 200
    camera.location = eye
    camera.rotation_euler = (Vector(target) - Vector(eye)).to_track_quat("-Z", "Y").to_euler()
    scene.collection.objects.link(camera)
    made.append(camera)
    scene.camera = camera
    world = scene.world or bpy.data.worlds.new("World")
    scene.world = world
    world.use_nodes = True
    world.node_tree.nodes["Background"].inputs[0].default_value = (.34, .36, .39, 1)
    world.node_tree.nodes["Background"].inputs[1].default_value = .8
    scene.view_settings.view_transform = "Standard"
    scene.render.engine = "CYCLES"
    scene.cycles.samples, scene.cycles.use_denoising = samples, True
    scene.render.film_transparent = transparent
    scene.render.resolution_x, scene.render.resolution_y = size
    scene.render.image_settings.file_format = "PNG"
    scene.render.filepath = str(path)
    bpy.ops.render.render(write_still=True)
    for ob in made:
        bpy.data.objects.remove(ob)


def icon(name, work, target, eye, lens):
    png = work / f"{name}.png"
    render(png, target, eye, lens, (256, 256), True, 64)
    to_paa(png, ADDON / f"{name}.paa", work)


# ---------------------------------------------------------------- main

def build_bag(work):
    materials = bag_materials()
    source = blender_object("bag source", bag(-1), None, materials)
    print("source", len(source.data.polygons), "faces", flush=True)
    meshes = [bag(i) for i in range(6)]
    layout = Layout(meshes[0], SIZE)
    lows = [blender_object(f"bag {i}", m, layout, [materials[0]], 0) for i, m in enumerate(meshes)]
    for ob in lows:
        print(ob.name, len(ob.data.polygons), "triangles")
        ob.hide_render = True
    print("bag: %.2f pixels per mm" % layout.scale)
    lows[0].hide_render = False
    maps = bake(lows[0], source, SIZE)
    fill_hidden(maps, layout, SIZE)
    maps["colour"] = stencil(maps["colour"], layout, SIZE, LABEL, (-40, 578), 214, 80, .74)
    maps["colour"] = stencil(maps["colour"], layout, SIZE, SMALL_LABEL, LABEL_AT, 105, 39, .85)
    save_textures("oe254_bag", maps, work)
    source.hide_render = True

    solid = Mesh()
    y = np.array([Y0 + 6, Y0 + 40, STRAPS[0], 0, STRAPS[1], 284, STRAPS[2], 576, STRAPS[3], Y1 - 40, Y1 - 6])
    a = np.arange(14) * 2 * math.pi / 14
    aa, yy = np.meshgrid(a, y)
    pts = body(aa, yy, False)
    pts[..., 0] *= .965
    pts[..., 2] = CENTRE_Z + (pts[..., 2] - CENTRE_Z) * .95
    first = solid.add(pts.reshape(-1, 3))
    k, none = 14, np.zeros((14, 2))
    for j in range(len(y) - 1):
        for i in range(k):
            n = (i + 1) % k
            p, q = first + j * k, first + (j + 1) * k
            solid.faces.append(([p + i, p + n, q + n, q + i], none[:4], "", 0))
    solid.faces.append(([first + i for i in range(k)][::-1], none, "", 0))
    solid.faces.append(([first + (len(y) - 1) * k + i for i in range(k)], none, "", 0))
    harness = Mesh()
    harness.verts, harness.faces, harness.count = list(solid.verts), list(solid.faces), solid.count
    for s in (-1, 1):
        flip = np.array((s, 1, 1))
        path = spline(SHOULDER[1:], 8) * flip
        harness.sweep("", path, radial(path * flip) * flip, [(-28, 1), (28, 1), (28, 9), (-28, 9)], 0)

    hull = [((-.165, -.23, .165), (.165, .82, .36))]
    cloth = "a3\\data_f\\penetration\\cloth.rvmat"
    bones = ("Spine2",)
    # A bag on the ground lies on this point: the middle of the side against the wearer, as in the game's own bags.
    # Without it the bag floats, for example when it is placed in Eden.
    contact = Lod(2e15)
    contact.points = [(0.0, (Y0 + Y1) / 2000, BACK_Z / 1000)]
    lods = [visual_lod(lows[i], r, "oe254_bag", lodnoshadow=1).whole("camo", *bones)
            for i, r in enumerate((1.0, 2.0, 4.0, 6.5, 10.0, 16.0))]
    lods += [visual_lod(lows[1], 1100.0, "oe254_bag", lodnoshadow=1).whole("camo", *bones),
             shadow_lod(10001.0, harness).whole(*bones), shadow_lod(11000.0, solid).whole(*bones),
             box_lod(1e13, hull, BAG_MASS).whole(*bones),
             contact,
             box_lod(6e15, hull).whole(*bones), box_lod(7e15, hull, material_path=cloth).whole(*bones)]
    # No memory LOD: with a "doplnovani" point the game lets the bag float above the ground when it is dropped
    save_p3d(SOURCE / "oe254_bag.p3d", lods)        # binarize_bag.py makes the game's version

    show(lows[0], "oe254_bag", work)
    middle = (0, .26, .29)
    icon("oe254_bag_ca", work, middle, (-1.5, 2.6, .75), 62)
    if os.environ.get("OE254_WORK"):
        render(work / "bag_back.png", (0, .2, .30), (-1.0, 2.1, .7), 58)
        render(work / "bag_front.png", middle, (1.4, -2.3, .85))
        render(work / "bag_close.png", (0, .3, .56), (-.35, 1.35, .72), 70)
        for i, ob in enumerate(lows):       # the versions side by side, to see how they differ
            show(ob, "oe254_bag", work)
            ob.hide_render, ob.location.x = i not in (2, 3, 4), (i - 3) * .55
        render(work / "bag_lods.png", (0, .2, .30), (-1.0, 2.9, .7), 50, (1500, 900))
        for i, ob in enumerate(lows):
            ob.hide_render, ob.location.x = i > 0, 0
        render(work / "bag_top.png", (0, .27, .70), (-.55, 1.15, 1.45), 62)
    for ob in lows:
        ob.hide_render = True


def build_mast(work):
    size = 2048
    materials = mast_materials()
    meshes = [mast(i) for i in range(4)]
    posts = [stake(i) for i in range(2)]
    both = Mesh()
    both.faces = meshes[0].faces + posts[0].faces
    layout = Layout(both, size)
    lows = [blender_object(f"mast {i}", m, layout, materials) for i, m in enumerate(meshes)]
    pegs = [blender_object(f"stake {i}", m, layout, materials) for i, m in enumerate(posts)]
    for ob in lows + pegs:
        print(ob.name, len(ob.data.polygons), "triangles")
    # Repeated parts share their place in the texture, so the mast bakes its own materials without occlusion
    pegs[0].select_set(True)
    maps = bake(lows[0], None, size)
    second = bake(pegs[0], None, size)
    used = second["colour"].sum(2) > 0
    for kind in ("colour", "surface"):
        empty = maps[kind].sum(2) == 0
        maps[kind][used & empty] = second[kind][used & empty]
    maps["normal"] = paint_mast(maps, layout, size)
    save_textures("oe254_mast", maps, work, True, ("as",))
    print("mast: %.2f pixels per mm" % layout.scale)

    column = [((-.05, 0, -.05), (.05, 4.7, .05)), ((-.045, 4.7, -.045), (.045, 9.8, .045)),
              ((-.13, 0, -.13), (.13, .02, .13))]
    metal = "a3\\data_f\\penetration\\metal_plate_thin.rvmat"
    solid = Mesh()
    solid.tube("", (0, 0, 0), (0, FEED + 250, 0), 25, 21, 6, 0)
    memory = {"interaction_point": (0, 1.2, 0)}
    ground = Lod(2e15)
    ground.points = [(x, 0.0, z) for x, z in ((-.13, -.13), (.13, -.13), (.13, .13), (-.13, .13))]
    ground.whole("landcontact")
    lods = [visual_lod(ob, r, "oe254_mast") for ob, r in zip(lows, (1.0, 2.5, 6.0, 14.0))]
    lods += [shadow_lod(10000.0, solid), box_lod(1e13, column, MAST_MASS), memory_lod(memory), ground, box_lod(6e15, column),
             box_lod(7e15, column, material_path=metal)]
    save_p3d(ADDON / "oe254_mast.p3d", lods)
    save_p3d(ADDON / "oe254_stake.p3d", [visual_lod(pegs[0], 1.0, "oe254_mast"), visual_lod(pegs[1], 4.0, "oe254_mast"),
                                         box_lod(1e13, [((-.02, -.25, -.004), (.02, .076, .004))], 1.0)])
    for ob in lows[1:] + pegs:
        ob.hide_render = True
    lows[0].hide_render = False
    for ob in (lows[0], pegs[0]):
        show(ob, "oe254_mast", work)
    if os.environ.get("OE254_WORK"):
        render(work / "mast_full.png", (0, 0, 5.9), (13, 17, 4), 42, (800, 1100))
        render(work / "mast_top.png", (0, 0, 9.55), (1.6, 2.4, 9.3), 60)
        render(work / "mast_base.png", (.1, .1, .25), (1.3, 1.9, 1.0), 55)
    lows[0].hide_render = True


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    temp = tempfile.TemporaryDirectory()
    work = Path(os.environ.get("OE254_WORK") or temp.name)
    work.mkdir(parents=True, exist_ok=True)
    ADDON.mkdir(parents=True, exist_ok=True)
    only = os.environ.get("OE254_ONLY", "")
    if only != "mast":
        build_bag(work)
    if only != "bag":
        build_mast(work)
    if os.environ.get("OE254_WORK"):
        bpy.ops.wm.save_as_mainfile(filepath=str(work / f"oe254{only}.blend"), compress=True)


if __name__ == "__main__":
    main()
