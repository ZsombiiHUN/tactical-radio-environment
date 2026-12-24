"""Build the Arma 3 world model of the AN/PRC-117F from the field model.

Run from the TRE root:
  blender -b --factory-startup --disable-autoexec extras/models/prc117f/AN-PRC-117F-Field.blend \\
    --python-exit-code 1 -P extras/models/prc117f/build_world_model.py

The field model is the bake source. A new mesh is built here from lofts and tubes, in millimetres and in the
frame of the front panel (x right, y up, z out of the panel). Every LOD uses the UV layout of the first one.

Environment:
  HEMTT          path of hemtt, default "hemtt"
  PRC117_WORK    keep the bakes, PNG textures and check renders in this folder
  PRC117_SIZE    texture size for quick trials, default 2048
  PRC117_MESH=1  stop after the mesh report, without baking or writing to the addon
"""
import math
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import zlib

import bmesh
import bpy
import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
import field_finish  # noqa: E402
import panel_rig  # noqa: E402

ADDON = Path.cwd() / "addons/sys_prc117f/Data/Models"
GAME_PATH = "z\\tre\\addons\\sys_prc117f\\data\\models\\"
SIZE = int(os.environ.get("PRC117_SIZE", 2048))   # texture size
PADDING = 5          # pixels around each UV chart
DENSITY = {"key ": 1.45, "rocker": 1.3, "keypad back": 0.1}      # texture share of charts by name
GREEN_UP = True      # normal map green channel, +Y like the SEM 52 SL and PRC-343 maps
KDU_LIFT = 3.0       # the keypad unit stands further off the panel than in the field model
KDU_GROW = 2.5       # and overhangs the casing at the top and bottom
MASS = 5.4           # kg, matches the inventory mass of 120
FRONT, BODY = 0, 1
ATLAS = ("front", "body")

# resolution, circle segment factor, corner segments, profile tolerance in mm
LODS = [(1.0, 1.0, 6, 0.0), (2.0, 0.6, 4, 0.3), (3.0, 0.4, 2, 0.9), (4.0, 0.25, 2, 2.2)]


# ---------------------------------------------------------------- geometry

def rounded(w, d, r, z, k, cx=0.0, cy=0.0):
    """Ring of a rounded rectangle, counter-clockwise, k segments per corner (0: square corners)."""
    pts, nrm = [], []
    for sx, sy, start in ((1, 1, 0), (-1, 1, 1), (-1, -1, 2), (1, -1, 3)):
        if not k:
            pts.append((cx + sx * w / 2, cy + sy * d / 2))
            nrm.append((sx, sy))
            continue
        for i in range(k + 1):
            a = (start + i / k) * math.pi / 2
            nrm.append((math.cos(a), math.sin(a)))
            pts.append((cx + sx * (w / 2 - r) + r * math.cos(a), cy + sy * (d / 2 - r) + r * math.sin(a)))
    return np.array(pts), np.array(nrm), z


def circle(r, z, n, cx=0.0, cy=0.0, phase=0.0, flute=0.0):
    a = np.arange(n) * 2 * math.pi / n + phase
    nrm = np.column_stack((np.cos(a), np.sin(a)))
    radius = r - flute * (np.arange(n) % 2)
    return nrm * radius[:, None] + (cx, cy), nrm, z


def simplify(points, tolerance):
    """Douglas-Peucker, returns the kept indices."""
    keep = {0, len(points) - 1}
    stack = [(0, len(points) - 1)]
    while stack:
        a, b = stack.pop()
        if b - a < 2:
            continue
        p, q = points[a], points[b]
        length = np.linalg.norm(q - p)
        inner = points[a + 1:b]
        if length < 1e-9:
            dist = np.linalg.norm(inner - p, axis=1)
        else:
            t = np.clip(((inner - p) @ (q - p)) / length ** 2, 0, 1)
            dist = np.linalg.norm(inner - (p + t[:, None] * (q - p)), axis=1)
        i = int(dist.argmax())
        if dist[i] > tolerance:
            keep.add(a + 1 + i)
            stack += [(a, a + 1 + i), (a + 1 + i, b)]
    return sorted(keep)


class Frame:
    """Places a loft: its z axis points out of the surface."""

    def __init__(self, origin=(0, 0, 0), out=(0, 0, 1), up=(0, 1, 0)):
        self.o = np.array(origin, float)
        self.z = np.array(out, float)
        self.y = np.array(up, float)
        self.x = np.cross(self.y, self.z)

    def __call__(self, pts, z):
        return self.o + pts[:, :1] * self.x + pts[:, 1:] * self.y + z * self.z


class Mesh:
    def __init__(self, lod):
        self.res, self.q, self.k, self.tol = LODS[lod]
        self.lod = lod
        self.verts, self.faces = [], []     # face: (vertex ids, uv in mm, atlas, chart name)

    def seg(self, n, least=6):
        return max(least, round(n * self.q))

    def add(self, pts):
        first = len(self.verts)
        self.verts += [tuple(p) for p in pts]
        return first

    def loft(self, name, rings, atlas=FRONT, frame=None, cap=True, end=False, strips=False):
        """Join rings from the centre of the visible side outwards. UVs unfold flat, or per side for the casing."""
        frame = frame or Frame()
        extra = [np.zeros(len(rings[0][0]))]
        for (p0, _, z0), (p1, n1, z1) in zip(rings, rings[1:]):
            lateral = ((p1 - p0) * n1).sum(1) / (n1 * n1).sum(1)
            extra.append(extra[-1] + np.hypot(lateral, z1 - z0) - lateral)
        profile = np.array([(*p[0], z) for p, _, z in rings])
        keep = simplify(profile, self.tol) if self.tol else range(len(rings))
        rings = [rings[i] for i in keep]
        extra = [extra[i] for i in keep]
        ids = [self.add(frame(p, z)) for p, _, z in rings]
        flat = [p + n * e[:, None] for (p, n, _), e in zip(rings, extra)]
        m = len(rings[0][0])
        if cap:
            self.faces.append(([ids[0] + j for j in range(m)], flat[0], atlas, name))
        if strips:
            self._strips(name, rings, extra, ids, atlas)
        else:
            for a, b, ua, ub in zip(ids, ids[1:], flat, flat[1:]):
                for j in range(m):
                    n = (j + 1) % m
                    self.faces.append(([a + j, b + j, b + n, a + n],
                                       np.array([ua[j], ub[j], ub[n], ua[n]]), atlas, name))
        if end:
            back = rings[-1][0] * (-1, 1)
            self.faces.append(([ids[-1] + j for j in reversed(range(m))], back[::-1], atlas, name + " end"))

    def _strips(self, name, rings, extra, ids, atlas):
        k, m = self.k, len(rings[0][0])
        half = k // 2
        for side in range(4):
            # From the middle of one corner arc to the middle of the next.
            run = [(side * (k + 1) + half + i) % m for i in range(k + 2)]
            axis = side % 2                                  # sides run top, left, bottom, right
            outward = 1 if side in (0, 3) else -1
            flat = side * (k + 1) + k                        # first point past the corner arc
            rows = []
            for (p, _, z), e in zip(rings, extra):
                q = p[run]
                step = np.concatenate(([0], np.cumsum(np.linalg.norm(np.diff(q, axis=0), axis=1))))
                lateral = p[flat][1 - axis] * outward
                start = rings[0][0][flat][1 - axis] * outward
                rows.append(np.column_stack((step - step[-1] / 2, np.full(len(run), -(e[flat] + lateral - start)))))
            for a, b, ua, ub in zip(ids, ids[1:], rows, rows[1:]):
                for i in range(len(run) - 1):
                    j, n = run[i], run[i + 1]
                    self.faces.append(([a + j, b + j, b + n, a + n],
                                       np.array([ua[i], ub[i], ub[i + 1], ua[i + 1]]), atlas, f"{name} {side}"))

    def block(self, name, frame, w, d, top, base, e=0.7, r=0.9, atlas=BODY, end=False, k=1):
        """Bar or pad with chamfered edges standing on a surface."""
        k = k if self.lod < 2 else 0
        rings = [rounded(w - 2 * e, d - 2 * e, max(r - e, 0.05), top, k),
                 rounded(w, d, r, top - e, k), rounded(w, d, r, base, k)]
        if end:
            rings[-1] = rounded(w, d, r, base + e, k)
            rings.append(rounded(w - 2 * e, d - 2 * e, max(r - e, 0.05), base, k))
        self.loft(name, rings, atlas, frame, end=end)

    def lathe(self, name, x, y, profile, n, z0=0.0, scale=1.0, **options):
        n = self.seg(n)
        self.loft(name, [circle(r * scale, z0 + z * scale, n, x, y) for r, z in profile], **options)

    def tube(self, name, path, r, n, atlas=FRONT, caps=False):
        path = np.array(path, float)
        length = np.concatenate(([0], np.cumsum(np.linalg.norm(np.diff(path, axis=0), axis=1))))
        keep = simplify(path, max(self.tol, 0.02))
        n = self.seg(n, 4 if self.lod > 1 else 5)
        up, first, prev = None, None, None
        for i in keep:
            t = path[min(i + 1, len(path) - 1)] - path[max(i - 1, 0)]
            t /= np.linalg.norm(t)
            if up is None:
                up = np.cross(t, np.eye(3)[np.abs(t).argmin()])
            up = up - t * (up @ t)
            up /= np.linalg.norm(up)
            side = np.cross(t, up)
            a = np.arange(n) * 2 * math.pi / n
            ids = self.add(path[i] + r * (np.cos(a)[:, None] * up + np.sin(a)[:, None] * side))
            if prev is not None:
                pid, pl = prev
                for j in range(n):
                    m, u0, u1 = (j + 1) % n, j * 2 * math.pi * r / n, (j + 1) * 2 * math.pi * r / n
                    self.faces.append(([pid + j, pid + m, ids + m, ids + j],
                                       np.array([(u0, pl), (u1, pl), (u1, length[i]), (u0, length[i])]), atlas, name))
            else:
                first = ids
            prev = (ids, length[i])
        if caps:
            disc = np.column_stack((np.cos(a), np.sin(a))) * r
            self.faces.append(([first + j for j in reversed(range(n))], (disc * (1, -1))[::-1], atlas, name + " start"))
            self.faces.append(([prev[0] + j for j in range(n)], disc, atlas, name + " stop"))


def handle_path(s):
    pts = [(114, 31, 0), (123.3, 31, 26)]
    for i in range(14):
        t = i * math.pi / 26
        pts.append((124 + 6.6 * math.sin(t), 24 + 7 * math.cos(t), 28 + 7.13 * math.sin(t)))
    pts += [(x, -y, z) for x, y, z in pts[::-1]]
    return [(s * x, y, z) for x, y, z in pts]


NUT = [(10.5, 6.4), (10.95, 6.0), (10.95, 3.0)]
RF = [(2.08, 20.5), (2.08, 22.6), (3.9, 22.6), (3.9, 20.2), (5.35, 20.2), (5.35, 22.75), (5.8, 23.1), (6.7, 23.1),
      (6.9, 22.8), (6.9, 14.0), (7.5, 13.9), (7.5, 12.9), (9.0, 12.8), (9.5, 11.2), (9.5, 8.0), (9.95, 7.3), (9.95, 6.3)]
MULTIPIN = [(7.1, 15.5), (7.95, 15.45), (8.25, 15.0), (8.25, 12.0), (9.0, 11.9), (9.5, 11.2), (9.5, 8.0),
            (9.95, 7.3), (9.95, 6.3)]


def build(lod):
    m = Mesh(lod)
    k, near, mid = m.k, lod == 0, lod < 2

    def nut(name, x, y, scale=1.0, z0=0.0):
        if near:
            m.lathe(name + " flange", x, y, [(11.5, 4.2), (11.5, 3.0)], 24, z0, scale, cap=False)
        m.loft(name + " nut", [circle(r * scale, z0 + z * scale, m.seg(40), x, y) for r, z in NUT], cap=False)

    # Casing: the front casting belongs to the detailed front texture.
    m.loft("panel", [rounded(222.6, 77.6, 6.4, 3.0, k), rounded(224, 79, 7, 2.3, k), rounded(224.4, 79.2, 7.5, 1.5, k),
                     rounded(226, 80, 8, 0.6, k)])
    m.loft("case", [rounded(*ring, k) for ring in (
        (226, 80, 8, 0.6), (226, 80, 8, -8.4), (225, 79.2, 8, -9.5), (225, 79, 8, -13), (224, 79, 8, -15.5),
        (224, 78, 2.2, -15.6), (224, 78, 2.2, -196.4), (224, 79, 8, -196.5), (224, 79, 8, -203.4),
        (223, 78.4, 8, -204.4), (223, 78.4, 8, -205.8), (223, 79.3, 8, -206), (225, 81.28, 9, -207),
        (225, 81.28, 9, -213), (223, 79.3, 8, -214), (223, 78, 9, -214.1), (223, 78, 9, -293), (225, 81.28, 9, -293.8),
        (225, 81.28, 9, -300), (223, 79.3, 8, -301), (223, 78, 9, -301.1), (223, 78, 9, -302), (219, 74, 7, -303.9))],
        BODY, cap=False, strips=True)
    rear = Frame((0, 0, 0), (0, 0, -1), (0, 1, 0))
    m.loft("rear", [rounded(219, 74, 7, 303.9, k)], BODY, rear)
    if mid:
        for x in (-90, 90):
            m.lathe(f"foot {x}", x, 0, [(6.7, 304.95), (7, 304.6), (7, 303.9)], 16, atlas=BODY, frame=rear)

    for s in (-1, 1):
        wall = lambda y, z: Frame((0, y, z), (s, 0, 0), (0, 0, 1))
        lid = lambda x, z: Frame((x, 0, z), (0, s, 0), (0, 0, 1))
        if lod < 3:
            for j in range(9):
                m.block(f"fin {s} {j}", wall((j - 4) * 5.8, -93), 2.4, 137, 113.2, 111.9)
            for j in range(8):
                m.block(f"rib {s} {j}", lid(0, -30 - j * 21.6), 164, 7.5, 40.55, 38.9, 0.9, 1.1)
            for x in (-87, 87):
                m.block(f"rail {s} {x}", lid(x, -106), 4, 170, 40.4, 38.9, 0.8, 1)
            for x in (-104, 104):
                m.block(f"skid {s} {x}", lid(x, -108), 7, 182, 39.9, 38.9, 0.6, 1)
            for z in (-22, -164, -192):
                m.block(f"clamp {s} {z}", wall(0, z), 58, 8, 113, 111.9, 0.7, 1.3)
            for y in (-29, 29):
                m.block(f"battery rail {s} {y}", wall(y, -253), 6, 77, 112.8, 111.4, 0.8, 1.3)
            m.block(f"latch lever {s}", wall(0, -226), 18, 31, 117.5, 115.4, 0.9, 1.3)
            m.block(f"latch hook {s}", wall(0, -194), 23, 6, 116.5, 111.9, 0.8, 1)
        m.block(f"latch base {s}", wall(0, -225), 28, 44, 113.5, 111.4, 0.8, 1)
        # Both kept in every LOD, the casing behind it has no usable bake.
        m.block(f"latch plate {s}", wall(0, -224), 23, 39, 115.5, 113.4, 0.9, 1.3)
        if mid:
            for z in (-214, -236):
                m.tube(f"latch pin {s} {z}", [(s * 117, -12, z), (s * 117, 12, z)], 2, 10, BODY, True)
            m.tube(f"bail {s}", [(s * 116, -9, -217), (s * 116, -9, -193), (s * 116, -8, -192), (s * 116, 8, -192),
                                 (s * 116, 9, -193), (s * 116, 9, -217)], 1.35, 8, BODY)
        for t in (-1, 1):
            m.block(f"boss {s} {t}", Frame((s * 112, t * 31, 0)), 15, 12, 2, -8, 1.3, 2.8, FRONT, True, 3)
            if mid:
                m.lathe(f"ferrule {s} {t}", s * 114, t * 31, [(3.8, 3.5), (4, 3.3), (4, 1.8)], 16)
        m.tube(f"handle {s}", handle_path(s), 2.75, 16)

    # Connectors
    for name, x in (("J5", 21), ("J8", 95)):
        m.lathe(name, x, 20, RF, 32)
        nut(name, x, 20)
    m.lathe("J6", 59, -22, MULTIPIN, 32)
    nut("J6", 59, -22)
    if lod < 3:
        m.lathe("J2", -103, 0, MULTIPIN, 24, 3 * (1 - 0.46), 0.46)
        nut("J2", -103, 0, 0.46, 3 * (1 - 0.46))
    # Under the dust cover only the visible collars are built.
    for name, y in (("J1", 19), ("J3", -20)):
        m.lathe(name, -90, y, MULTIPIN[5:], 32, cap=False)
        nut(name, -90, y)
        m.lathe(name + " cover", -90, y, [(7.6, 21), (8.9, 20.5), (9.5, 19.2), (9.5, 12.9), (9.75, 12.7), (9.75, 11.1),
                                          (9.4, 11.1)], 32)
    m.block("cover bridge", Frame((-90, -0.5, 0)), 10, 36, 20.7, 15.3, 1.3, 4, FRONT, True, 3)
    if mid:
        cord = [(-90 - 40 * t, 1 - 6 * math.sin(math.pi * t), 21 + 16 * t) for t in np.linspace(0, 1, 25)]
        m.tube("cord", cord, 0.88, 8)
        m.tube("cord lashing", [(-130.5 + 3.5 * math.cos(a), -1.3 + a * 1.35 / (2 * math.pi), 35 + 3.5 * math.sin(a))
                                for a in np.linspace(0, 8 * math.pi, 49 if near else 33)], 0.74, 6)
        m.tube("cord tie", [(-90 + 5 * math.cos(a), 0, 18 + 3.55 * math.sin(a))
                            for a in np.linspace(0, 2 * math.pi, 17)], 0.8, 6)
        m.tube("cord end", [(-131, 0, 38), (-126, -2, 36), (-123, -12, 32), (-119, -14, 31)], 0.95, 6, caps=True)

    # Mode selector and ground terminal
    m.lathe("selector", 21, -16, [(1.9, 19.4), (2.4, 18.8), (2.45, 18.4), (3.5, 18.35), (5.4, 18), (6, 17.3), (6, 15)], 28)
    if mid:
        flutes = 32
        m.loft("selector grip", [circle(5.8, 15.2, flutes, 21, -16), circle(6.95, 14.8, flutes, 21, -16, flute=0.55),
                                 circle(6.95, 7, flutes, 21, -16, flute=0.55)], cap=False)
        m.lathe("selector base", 21, -16, [(6.4, 7.1), (7, 6.7), (7, 5.2), (8.3, 5.2), (8.5, 5), (8.5, 3)], 28, cap=False)
    else:
        m.lathe("selector grip", 21, -16, [(6.5, 15), (6.7, 3)], 28, cap=False)
    m.lathe("ground", 106, 0, [(4.3, 18), (4.5, 17.8), (4.5, 16.5), (5, 16.4), (5, 11.5), (3.5, 11.5), (3.5, 7.5),
                               (5.5, 7.4), (5.5, 5), (6.5, 4.9), (6.5, 3)], 24)

    # Keypad display unit, z measured on the raised unit
    z, d = KDU_LIFT, 78.6 + 2 * KDU_GROW
    ck = 4 if near else 2 if mid else 1
    m.loft("display", [rounded(55.6, 17.6, 1, 8.68 + z, ck, -35, 21), rounded(56.8, 18.7, 1.5, 8.7 + z, ck, -35, 21),
                       rounded(57, 18.9, 1.6, 10.5 + z, ck, -35, 21)])
    m.loft("keypad", [rounded(57, 18.9, 1.6, 10.5 + z, ck, -35, 21), rounded(72.8, d - 1.2, 3.4, 10.5 + z, ck, -35),
                      rounded(74, d, 4, 9.9 + z, ck, -35), rounded(74, d, 4, 6 + z, ck, -35),
                      rounded(74.9, d + 0.4, 4, 5.8 + z, ck, -35), rounded(74.9, d + 0.4, 4, 1.8, ck, -35)], cap=False,
           end=False)
    m.loft("keypad back", [rounded(74.9, d + 0.4, 4, -1.8, ck, 35)], frame=Frame((0, 0, 0), (0, 0, -1), (0, 1, 0)))
    for row in range(3):
        for col in range(6):
            x, y = -62.5 + 11 * col, -2 - 10.8 * row
            if row and col in (0, 5):
                continue
            key = [(3.3, 14.49), (3.72, 14.3), (3.9, 13.9), (3.9, 12.8), (4.15, 13), (4.43, 12.6), (4.43, 11.2),
                   (4.85, 11.1), (4.85, 10.5)]
            if lod > 1:
                m.loft(f"key {row}{col}", [circle(3.3, 12.6 + z, 6, x, y)])
            else:
                m.lathe(f"key {row}{col}", x, y, key, 20, z)
    for x in (-62.5, -7.5):
        rk = 4 if near else 2 if mid else 0
        rings = [rounded(6.7, 18, 3.1, 14.75 + z, rk, x, -18.3), rounded(8.1, 19.4, 3.8, 14.3 + z, rk, x, -18.3),
                 rounded(8.5, 19.8, 4, 13.7 + z, rk, x, -18.3), rounded(8.5, 19.8, 4, 11.8 + z, rk, x, -18.3),
                 rounded(9.6, 20.8, 4.6, 11.7 + z, rk, x, -18.3), rounded(9.6, 20.8, 4.6, 10.5 + z, rk, x, -18.3)]
        m.loft(f"rocker {x}", rings)
    if mid:
        for x in (-68.7, -1.3):
            for y in (-38, 38):
                m.lathe(f"screw {x} {y}", x, y, [(2.1, 11.45), (2.5, 11.2), (2.5, 10.8), (2.9, 10.7), (2.9, 10.5)], 14, z)
    return m


# ---------------------------------------------------------------- UV layout

def pack(sizes, scale):
    """Skyline packing of (name, w, h) in mm into one SIZE square. Returns {name: (x, y, turned)} or None."""
    line = [(0, 0, SIZE)]                      # x, y, width
    out = {}
    for name, w, h in sorted(sizes, key=lambda c: -max(c[1:])):
        best = None
        for turned in (False, True):
            bw = math.ceil((h if turned else w) * scale) + 2 * PADDING
            bh = math.ceil((w if turned else h) * scale) + 2 * PADDING
            for i, (x, _, _) in enumerate(line):
                if x + bw > SIZE:
                    break
                y, left, j = 0, bw, i
                while left > 0:
                    y = max(y, line[j][1])
                    left -= line[j][2]
                    j += 1
                if y + bh <= SIZE and (best is None or (y + bh, x) < best[0]):
                    best = ((y + bh, x), x, y, bw, bh, turned)
        if best is None:
            return None
        _, x, y, bw, bh, turned = best
        out[name] = (x + PADDING, y + PADDING, turned)
        new = []
        for sx, sy, sw in line:
            if sx + sw <= x or sx >= x + bw:
                new.append((sx, sy, sw))
                continue
            if sx < x:
                new.append((sx, sy, x - sx))
            if sx + sw > x + bw:
                new.append((x + bw, sy, sx + sw - x - bw))
        new.append((x, y + bh, bw))
        line = []
        for part in sorted(new):
            if line and line[-1][1] == part[1]:
                line[-1] = (line[-1][0], part[1], line[-1][2] + part[2])
            else:
                line.append(part)
    return out


class Layout:
    def __init__(self, mesh):
        self.boxes, self.places, self.scale = {}, {}, {}
        for _, uv, atlas, chart in mesh.faces:
            lo, hi = self.boxes.get((atlas, chart), (np.full(2, np.inf), np.full(2, -np.inf)))
            self.boxes[atlas, chart] = (np.minimum(lo, np.min(uv, 0)), np.maximum(hi, np.max(uv, 0)))
        for atlas in (FRONT, BODY):
            sizes = [(c, *((hi - lo) * self.density(c))) for (a, c), (lo, hi) in self.boxes.items() if a == atlas]
            low, high = 0.5, 30.0
            while high - low > 0.02:
                middle = (low + high) / 2
                low, high = (middle, high) if pack(sizes, middle) else (low, middle)
            self.scale[atlas] = low
            self.places[atlas] = pack(sizes, low)

    @staticmethod
    def density(chart):
        return next((d for start, d in DENSITY.items() if chart.startswith(start)), 1.0)

    def __call__(self, uv, atlas, chart):
        lo, hi = self.boxes[atlas, chart]
        x, y, turned = self.places[atlas][chart]
        p = np.clip(uv, lo - 0.01, hi + 0.01) - lo
        if turned:
            p = np.column_stack(((hi - lo)[1] - p[:, 1], p[:, 0]))
        return (p * self.scale[atlas] * self.density(chart) + (x, y)) / SIZE


def to_field(p):
    """Panel frame in millimetres to the axes and position of the field model."""
    return ((p[0]) / 1000, (-133.5 - p[2]) / 1000, (40.64 + p[1]) / 1000)


def blender_object(name, m, layout, materials):
    me = bpy.data.meshes.new(name)
    me.from_pydata([to_field(v) for v in m.verts], [], [f[0] for f in m.faces])
    for mat in materials:
        me.materials.append(mat)
    uv = me.uv_layers.new(name="UVMap")
    for poly, (_, coords, atlas, chart) in zip(me.polygons, m.faces):
        poly.material_index = atlas
        poly.use_smooth = True
        for li, c in zip(poly.loop_indices, layout(coords, atlas, chart)):
            uv.data[li].uv = c
    me.update()
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    bm = bmesh.new()
    bm.from_mesh(me)
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=2e-6)
    bmesh.ops.triangulate(bm, faces=bm.faces, ngon_method="BEAUTY")
    dead = [f for f in bm.faces if f.calc_area() < 1e-11]
    bmesh.ops.delete(bm, geom=dead, context="FACES")
    for e in bm.edges:
        e.smooth = len(e.link_faces) == 2 and e.calc_face_angle(4) < math.radians(62)
    bm.to_mesh(me)
    bm.free()
    mod = ob.modifiers.new("Weighted normals", "WEIGHTED_NORMAL")
    mod.keep_sharp = True
    mod.weight = 80
    dg = bpy.context.evaluated_depsgraph_get()
    done = bpy.data.meshes.new_from_object(ob.evaluated_get(dg), depsgraph=dg)
    ob.modifiers.clear()
    ob.data = done
    return ob


# ---------------------------------------------------------------- bake source

def prepare_source():
    """Corrections against the reference photos, made on the open copy only."""
    obs, mats = bpy.context.scene.objects, bpy.data.materials
    mats["Silicone"].node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (.013, .013, .013, 1)

    unit = obs["KDU casting"].parent
    unit.location.y -= KDU_LIFT / 1000
    for name in ("KDU casting", "Bezel.018"):
        for v in obs[name].data.vertices:
            if abs(v.co.y) > .03:
                v.co.y += math.copysign(KDU_GROW / 1000, v.co.y)
    spacer = obs["Bezel.018"]
    spacer.scale.z = 1.8
    spacer.location.z = .0024
    for i in range(320, 332):
        o = obs[f"Terminal.{i}"]
        o.location.y = math.copysign(.038, o.location.y)

    field_finish.apply()

    # Solid arrow symbols instead of typed characters.
    arc = [(math.cos(a), math.sin(a)) for a in np.linspace(0, math.pi, 17)]
    shapes = {"^": [(1.0 * x, 1.05 * y - .5) for x, y in arc], "V": [(-1.0 * x, .5 - 1.05 * y) for x, y in arc],
              ">": [(-1.15, -1.3), (-.1, -1.3), (.75, -.75), (1.3, 0), (.75, .75), (-.1, 1.3), (-1.15, 1.3)]}
    shapes["<"] = [(-x, -y) for x, y in shapes[">"]]
    found = 0
    for o in list(obs):
        if o.type != "FONT" or o.data.body not in shapes or o.parent not in panel_rig.keys.values():
            continue
        body = o.data.body
        me = bpy.data.meshes.new("Arrow")
        me.from_pydata([(x / 1000, y / 1000, 0) for x, y in shapes[body]], [], [list(range(len(shapes[body])))])
        me.materials.append(o.active_material)
        arrow = bpy.data.objects.new("Arrow", me)
        bpy.context.scene.collection.objects.link(arrow)
        arrow.parent = o.parent
        arrow.location = (0, -.00133 if body in "^V" else 0, o.location.z)
        o.hide_render = True
        o.hide_set(True)
        found += 1
    assert found == 4, f"expected four arrow legends, found {found}"
    bpy.context.view_layer.update()
    studio = {o for c in bpy.data.collections if c.name.startswith("Studio") for o in c.all_objects}
    return join([o for o in obs if o.type in ("MESH", "CURVE", "FONT") and o not in studio and not o.hide_render])


def join(parts):
    """One bake source: Blender runs a whole pass per selected object, which takes hours with 780 of them."""
    dg = bpy.context.evaluated_depsgraph_get()
    copies = []
    for o in parts:
        me = bpy.data.meshes.new_from_object(o.evaluated_get(dg), preserve_all_data_layers=True, depsgraph=dg)
        me.transform(o.matrix_world)
        if o.matrix_world.determinant() < 0:
            me.flip_normals()
        if me.uv_layers:
            me.uv_layers.active.name = "Source"
        copy = bpy.data.objects.new("Source", me)
        bpy.context.scene.collection.objects.link(copy)
        copies.append(copy)
        o.hide_render = True
    bpy.ops.object.select_all(action="DESELECT")
    for o in copies:
        o.select_set(True)
    # The panel texture coordinates have to survive, so an object that has them leads.
    lead = next(o for o in copies if o.data.uv_layers)
    bpy.context.view_layer.objects.active = lead
    bpy.ops.object.join()
    lead.name = "Bake source"
    layer = lead.data.uv_layers["Source"]
    layer.active = layer.active_render = True
    return [lead]


def emission(kind):
    """Show base colour, or roughness and metalness, as light so they bake without shading."""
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


def bake(low, source, materials):
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.cycles.use_denoising = False
    scene.cycles.use_auto_tile = False
    bpy.ops.object.select_all(action="DESELECT")
    for o in source:
        o.hide_set(False)
        o.select_set(True)
    low.select_set(True)
    bpy.context.view_layer.objects.active = low
    result = {}
    # Samples spread over each pixel. A larger bake needs gigabytes and spills to the temp folder.
    for kind, samples in (("colour", 32), ("surface", 32), ("normal", 16), ("ao", 48)):
        images = []
        for mat in materials:
            image = bpy.data.images.new(f"{mat.name} {kind}", SIZE, SIZE, float_buffer=True)
            image.colorspace_settings.name = "Non-Color"
            node = mat.node_tree.nodes.get("Bake") or mat.node_tree.nodes.new("ShaderNodeTexImage")
            node.name = "Bake"
            node.image = image
            mat.node_tree.nodes.active = node
            images.append(image)
        restore = emission(kind) if kind in ("colour", "surface") else None
        scene.cycles.samples = samples
        options = {"normal_space": "TANGENT", "normal_g": "POS_Y" if GREEN_UP else "NEG_Y"} if kind == "normal" else {}
        bpy.ops.object.bake(type={"normal": "NORMAL", "ao": "AO"}.get(kind, "EMIT"), use_selected_to_active=True,
                            use_cage=False, cage_extrusion=.0013, max_ray_distance=.0045, margin=16,
                            margin_type="EXTEND", use_clear=True, **options)
        if restore:
            restore()
        for atlas, image in enumerate(images):
            px = np.empty(len(image.pixels), "f4")
            image.pixels.foreach_get(px)
            result[atlas, kind] = px.reshape(SIZE, SIZE, 4)[::-1, :, :3].copy()
            bpy.data.images.remove(image)
        print("baked", kind, flush=True)
    return result


# ---------------------------------------------------------------- textures

def textures(maps, atlas):
    colour = np.clip(maps[atlas, "colour"], 0, 1)
    rough, metal = (np.clip(maps[atlas, "surface"][..., i:i + 1], 0, 1) for i in (0, 1))
    ao = np.clip(maps[atlas, "ao"][..., :1], 0, 1)
    normal = maps[atlas, "normal"] * 2 - 1
    normal /= np.maximum(np.linalg.norm(normal, axis=2, keepdims=True), 1e-6)
    smooth = 1 - rough
    # The Super shader has no metalness: bare metal gets a darker base and a stronger highlight.
    base = colour * (1 - .35 * metal) * (.72 + .28 * ao)
    srgb = np.where(base <= .0031308, base * 12.92, 1.055 * np.maximum(base, 1e-6) ** (1 / 2.4) - .055)
    specular = np.clip((.10 + .55 * metal * smooth + .32 * smooth ** 2) * (.4 + .6 * ao), 0, 1)
    gloss = np.clip(.12 + .75 * smooth, 0, 1)
    one = np.ones_like(ao)
    as_rgb = lambda *c: np.concatenate(c, 2)
    return {"co": srgb, "nohq": normal * .5 + .5, "as": as_rgb(one, ao, one), "smdi": as_rgb(one, specular, gloss)}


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


def save_textures(maps, work, output):
    hemtt = os.environ.get("HEMTT", "hemtt")
    for atlas, name in enumerate(ATLAS):
        for kind, data in textures(maps, atlas).items():
            png = work / f"prc117f_{name}_{kind}.png"
            save_png(png, data)
            source = png
            if kind == "nohq":
                source = work / f"prc117f_{name}_swizzled.png"
                x, y, z = (data[..., i:i + 1] for i in range(3))
                save_png(source, np.concatenate((np.zeros_like(x), y, z, 1 - x), 2))
            paa = work / f"prc117f_{name}_{kind}.paa"
            paa.unlink(missing_ok=True)
            subprocess.run([hemtt, "utils", "paa", "convert", source, paa], check=True, stdout=subprocess.DEVNULL)
            packed = paa.read_bytes()
            (output / paa.name).write_bytes(add_swizzle(packed) if kind == "nohq" else packed)


# ---------------------------------------------------------------- P3D

class Lod:
    """Arma axes: x right, y out of the panel, z to the top of the panel. Swapping two axes reverses the winding."""

    def __init__(self, resolution):
        self.resolution = resolution
        self.points, self.normals, self.faces, self.sharp, self.groups, self.mass = [], [], [], [], {}, None

    @staticmethod
    def place(co):
        # The field model already has its depth centred on the origin.
        return (co[0], -co[1], co[2] - .04064)

    def write(self, put, raw):
        put("4s6I", b"P3DM", 28, 256, len(self.points), len(self.normals), len(self.faces), 0)
        for p in self.points:
            put("3fI", *p, 0)
        for n in self.normals:
            put("3f", *n)
        for corners, texture, material in self.faces:
            put("I", len(corners))
            for c in corners:
                put("2I2f", *c)
            raw(bytes(16 * (4 - len(corners))))
            put("I", 0)
            raw(texture.encode() + b"\0" + material.encode() + b"\0")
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
        tag("#EndOfFile#", b"")
        put("f", self.resolution)


def visual_lod(ob, resolution, textured=True):
    lod, me = Lod(resolution), ob.data
    lod.points = [lod.place(v.co) for v in me.vertices]
    seen = {}
    uv = me.uv_layers.active.data
    for poly in me.polygons:
        corners = []
        for li in poly.loop_indices:
            n = me.corner_normals[li].vector
            key = tuple(round(-c, 5) for c in (n.x, -n.y, n.z))      # stored pointing inwards
            if key not in seen:
                seen[key] = len(seen)
            u, v = uv[li].uv
            corners.append((me.loops[li].vertex_index, seen[key], u, 1 - v))
        name = f"{GAME_PATH}prc117f_{ATLAS[poly.material_index]}"
        lod.faces.append((corners, *((name + "_co.paa", name + ".rvmat") if textured else ("", ""))))
    lod.normals = list(seen)
    sharp = me.attributes.get("sharp_edge")
    lod.sharp = [tuple(e.vertices) for e, s in zip(me.edges, sharp.data) if s.value] if sharp else []
    return lod


def shadow_lod():
    """Closed, simple volume just inside the visible mesh."""
    m = Mesh(3)
    m.loft("shadow", [rounded(222, 77, 7, 2, 2), rounded(222, 77, 7, -302, 2)], end=True)
    m.loft("shadow", [rounded(73, 82, 3, 13, 0, -35), rounded(73, 82, 3, 0, 0, -35)], end=True)
    for s in (-1, 1):
        m.tube("shadow", handle_path(s), 2.5, 16, caps=True)
        for t in (-1, 1):
            m.loft("shadow", [rounded(14, 11, 0, 1, 0, s * 112, t * 31), rounded(14, 11, 0, -7, 0, s * 112, t * 31)], end=True)
    for x, y in ((21, 20), (95, 20), (59, -22), (-90, 19), (-90, -20)):
        m.loft("shadow", [circle(8, 19, 6, x, y), circle(8, 0, 6, x, y)], end=True)
    ob = blender_object("shadow", m, lambda uv, *_: np.zeros((len(uv), 2)), [])
    for edge in ob.data.edges:
        edge.use_edge_sharp = True
    lod = visual_lod(ob, 1e4, False)
    count = {}
    for f in lod.faces:
        ids = [c[0] for c in f[0]]
        for a, b in zip(ids, ids[1:] + ids[:1]):
            count[a, b] = count.get((a, b), 0) + 1
    assert all(n == 1 and count.get((b, a)) == 1 for (a, b), n in count.items()), "shadow volume is not closed"
    return lod


def geometry_lod():
    lod = Lod(1e13)
    boxes = [((-113, -40.6, -304), (113, 40.6, 3)), ((-72.4, -42, 3), (2.4, 42, 17)), ((-101, -32, 3), (-79, 31, 21)),
             ((10, -33, 3), (106, 32, 20)), ((-131, -31, 0), (-112, 31, 36)), ((112, -31, 0), (131, 31, 36))]
    lod.normals = [(-1, 0, 0), (1, 0, 0), (0, -1, 0), (0, 1, 0), (0, 0, -1), (0, 0, 1)]
    for i, (lo, hi) in enumerate(boxes):
        first = len(lod.points)
        for z in (0, 1):
            for x, y in ((0, 0), (1, 0), (1, 1), (0, 1)):
                corner = [(lo, hi)[pick][axis] for axis, pick in enumerate((x, y, z))]
                lod.points.append(Lod.place(to_field(corner)))
        # Outward counter-clockwise in the panel frame, normals stored inwards in Arma axes.
        for ids, normal in (((3, 2, 1, 0), 3), ((4, 5, 6, 7), 2), ((0, 1, 5, 4), 5), ((2, 3, 7, 6), 4),
                            ((1, 2, 6, 5), 0), ((3, 0, 4, 7), 1)):
            lod.faces.append(([(first + j, normal, 0.0, 0.0) for j in ids], "", ""))
        lod.groups[f"Component{i + 1:02d}"] = set(range(first, first + 8))
    lod.mass = MASS
    return lod


def save_p3d(path, lods):
    out = bytearray()

    def put(fmt, *values):
        out.extend(struct.pack("<" + fmt, *values))
    put("4s2I", b"MLOD", 257, len(lods))
    for lod in lods:
        lod.write(put, out.extend)
    path.write_bytes(out)


# ---------------------------------------------------------------- main

def main():
    source = prepare_source()
    materials = []
    for name in ATLAS:
        mat = bpy.data.materials.new("prc117f " + name)
        mat.use_nodes = True
        materials.append(mat)
    meshes = [build(i) for i in range(len(LODS))]
    layout = Layout(meshes[0])
    lows = [blender_object(f"LOD {LODS[i][0]:g}", m, layout, materials) for i, m in enumerate(meshes)]
    for ob in lows:
        print(f"{ob.name}: {len(ob.data.polygons)} triangles, {len(ob.data.vertices)} points", flush=True)
    print("pixels per mm:", {ATLAS[a]: round(s, 2) for a, s in layout.scale.items()})
    lods = [visual_lod(ob, LODS[i][0]) for i, ob in enumerate(lows)] + [shadow_lod(), geometry_lod()]
    bpy.data.objects["shadow"].hide_render = True
    for ob in lows[1:]:
        ob.hide_render = True
    temp = tempfile.TemporaryDirectory()
    work = Path(os.environ.get("PRC117_WORK") or temp.name)
    work.mkdir(parents=True, exist_ok=True)
    if os.environ.get("PRC117_MESH"):
        save_p3d(work / "PRC117F.p3d", lods)
    else:
        ADDON.mkdir(parents=True, exist_ok=True)
        save_textures(bake(lows[0], source, materials), work, ADDON)
        save_p3d(ADDON / "PRC117F.p3d", lods)
    if os.environ.get("PRC117_WORK"):
        bpy.ops.wm.save_as_mainfile(filepath=str(work / "world_model.blend"), copy=True, compress=True)


main()
