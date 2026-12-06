#!/usr/bin/env python3
"""Converts the visual LOD of an Arma MLOD .p3d into Wavefront OBJ + MTL, for rendering in Blender.

Textures referenced as \\z\\tre\\addons\\... are resolved inside the repo; .paa textures are converted to
.png next to the OBJ with `hemtt utils paa convert`. For an .rvmat, its first _co/_ca texture is used.

Usage: python tools/logo/mlod2obj.py <model.p3d> <out dir> [--info]
  --info only prints the LODs (resolution, points, faces, textures).
"""
import os
import re
import struct
import subprocess
import sys

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))


class Reader:
    def __init__(self, data):
        self.data, self.pos = data, 0

    def take(self, fmt):
        values = struct.unpack_from("<" + fmt, self.data, self.pos)
        self.pos += struct.calcsize("<" + fmt)
        return values

    def u32(self):
        return self.take("I")[0]

    def raw(self, n):
        chunk = self.data[self.pos:self.pos + n]
        self.pos += n
        return chunk

    def asciiz(self):
        end = self.data.index(b"\0", self.pos)
        text = self.data[self.pos:end].decode("latin-1")
        self.pos = end + 1
        return text


def read_lod(r):
    magic = r.raw(4)
    if magic != b"P3DM":
        raise ValueError("expected P3DM, got %r at %d" % (magic, r.pos - 4))
    r.take("II")  # version
    n_points, n_normals, n_faces = r.take("III")
    r.u32()  # flags
    points = [r.take("fffI")[:3] for _ in range(n_points)]
    normals = [r.take("fff") for _ in range(n_normals)]
    faces = []
    for _ in range(n_faces):
        n_verts = r.u32()
        verts = [r.take("IIff") for _ in range(4)][:n_verts]
        r.u32()  # face flags
        texture, material = r.asciiz(), r.asciiz()
        faces.append((verts, texture, material))
    if r.raw(4) != b"TAGG":
        raise ValueError("expected TAGG")
    while True:
        r.raw(1)  # active
        name = r.asciiz()
        size = r.u32()
        r.raw(size)
        if name == "#EndOfFile#":
            break
    resolution = r.take("f")[0]
    return {"resolution": resolution, "points": points, "normals": normals, "faces": faces}


def read_mlod(path):
    r = Reader(open(path, "rb").read())
    if r.raw(4) != b"MLOD":
        raise ValueError("not an MLOD p3d (binarized ODOL files are not supported)")
    r.u32()
    return [read_lod(r) for _ in range(r.u32())]


def repo_path(arma_path):
    """\\z\\tre\\addons\\x\\y.paa -> <repo>/addons/x/y.paa, matching case-insensitively."""
    rel = arma_path.replace("\\", "/").lstrip("/")
    rel = re.sub(r"^z/tre/", "", rel, flags=re.I)
    current = REPO
    for part in rel.split("/"):
        if not os.path.isdir(current):
            return None
        match = [e for e in os.listdir(current) if e.lower() == part.lower()]
        if not match:
            return None
        current = os.path.join(current, match[0])
    return current


def rvmat_texture(rvmat):
    text = open(rvmat, encoding="latin-1").read()
    for t in re.findall(r'texture\s*=\s*"([^"]+\.paa)"', text, re.I):
        if re.search(r"_(co|ca)\.paa$", t, re.I):
            return t
    return None


def png_for(arma_path, out_dir, cache):
    """Converts a referenced .paa to .png in out_dir, returns the png file name or None."""
    if not arma_path:
        return None
    if arma_path in cache:
        return cache[arma_path]
    source = repo_path(arma_path)
    result = None
    if source and source.lower().endswith(".paa"):
        name = os.path.splitext(os.path.basename(source))[0] + ".png"
        target = os.path.join(out_dir, name)
        if not os.path.exists(target):
            subprocess.run(["hemtt", "utils", "paa", "convert", source, target], check=True, capture_output=True)
        result = name
    cache[arma_path] = result
    return result


def material_name(texture, material):
    key = texture or material or "none"
    return re.sub(r"[^A-Za-z0-9_]", "_", os.path.basename(key)) or "none"


def write_obj(lod, out_dir, stem):
    cache = {}
    materials = {}
    for _, texture, material in lod["faces"]:
        name = material_name(texture, material)
        if name in materials:
            continue
        png = png_for(texture, out_dir, cache) if texture.lower().endswith(".paa") else None
        if png is None and material:
            rv = repo_path(material)
            if rv:
                png = png_for(rvmat_texture(rv), out_dir, cache)
        materials[name] = png

    with open(os.path.join(out_dir, stem + ".mtl"), "w") as mtl:
        for name, png in materials.items():
            mtl.write("newmtl %s\nKd 0.6 0.6 0.6\n" % name)
            if png:
                mtl.write("map_Kd %s\n" % png)
            mtl.write("\n")

    with open(os.path.join(out_dir, stem + ".obj"), "w") as obj:
        obj.write("mtllib %s.mtl\n" % stem)
        # Arma: x right, y up, z forward (left-handed). OBJ/Blender import: y up, -z forward. Flip z.
        for x, y, z in lod["points"]:
            obj.write("v %.6f %.6f %.6f\n" % (x, y, -z))
        for x, y, z in lod["normals"]:
            obj.write("vn %.6f %.6f %.6f\n" % (-x, -y, z))  # MLOD normals point inward
        uv_index = 0
        current = None
        lines = []
        for verts, texture, material in lod["faces"]:
            name = material_name(texture, material)
            if name != current:
                lines.append("usemtl %s\n" % name)
                current = name
            refs = []
            for point, normal, u, v in verts:
                obj.write("vt %.6f %.6f\n" % (u, 1 - v))
                uv_index += 1
                refs.append("%d/%d/%d" % (point + 1, uv_index, normal + 1))
            # MLOD winding is clockwise seen from outside; flipping z already mirrors it to counter-clockwise
            lines.append("f %s\n" % " ".join(refs))
        obj.writelines(lines)
    return materials


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    if len(args) < 1:
        print(__doc__)
        return 2
    lods = read_mlod(args[0])
    if "--info" in sys.argv:
        for lod in lods:
            textures = sorted({t or m for _, t, m in lod["faces"]})
            print("res %-12g points %-6d faces %-6d %s" % (lod["resolution"], len(lod["points"]), len(lod["faces"]), textures[:4]))
        return 0
    visual = min((l for l in lods if l["resolution"] < 1000), key=lambda l: l["resolution"])
    out = args[1]
    os.makedirs(out, exist_ok=True)
    stem = os.path.splitext(os.path.basename(args[0]))[0]
    materials = write_obj(visual, out, stem)
    print("wrote %s.obj: %d points, %d faces, materials %s" % (stem, len(visual["points"]), len(visual["faces"]), materials))
    return 0


if __name__ == "__main__":
    sys.exit(main())
