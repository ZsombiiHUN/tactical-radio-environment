#!/usr/bin/env python3
"""List or rewrite the texture/material paths stored in unbinarized (MLOD) .p3d models.

MLOD stores each face's texture and material as null-terminated strings, so a path can change length
without touching any other part of the file. Every model is parsed and written back unchanged first;
a model is only rewritten if that round trip reproduces it byte for byte.

Usage:
  python tools/mlod_paths.py list <file.p3d>...
  python tools/mlod_paths.py replace <old prefix> <new prefix> <file.p3d>...   (prefix match is case-insensitive)
"""
import struct
import sys


class MlodError(Exception):
    pass


class Reader:
    def __init__(self, data):
        self.data = data
        self.pos = 0

    def take(self, n):
        if self.pos + n > len(self.data):
            raise MlodError(f"unexpected end of file at {self.pos}")
        chunk = self.data[self.pos:self.pos + n]
        self.pos += n
        return chunk

    def u32(self):
        return struct.unpack("<I", self.take(4))[0]

    def asciiz(self):
        end = self.data.index(b"\x00", self.pos)
        value = self.data[self.pos:end]
        self.pos = end + 1
        return value


def parse(data):
    """Returns a list of parts: bytes to copy, or ("path", value) for a face texture/material string."""
    r = Reader(data)
    parts = []
    if r.take(4) != b"MLOD":
        raise MlodError("not an MLOD model")
    version = r.u32()
    lod_count = r.u32()
    parts.append(b"MLOD" + struct.pack("<II", version, lod_count))
    for _ in range(lod_count):
        start = r.pos
        signature = r.take(4)
        if signature != b"P3DM":
            raise MlodError(f"unsupported LOD signature {signature!r}")
        _major, _minor, points, normals, faces, _flags = struct.unpack("<6I", r.take(24))
        r.take(points * 16 + normals * 12)
        parts.append(data[start:r.pos])
        for _ in range(faces):
            face_start = r.pos
            r.take(4 + 4 * 16 + 4)  # vertex count, 4 vertices, flags
            parts.append(data[face_start:r.pos])
            parts.append(("path", r.asciiz()))
            parts.append(("path", r.asciiz()))
        tag_start = r.pos
        if r.take(4) != b"TAGG":
            raise MlodError("TAGG section missing")
        while True:
            r.take(1)  # active flag
            name = r.asciiz()
            size = r.u32()
            r.take(size)
            if name == b"#EndOfFile#":
                break
        r.take(4)  # resolution
        parts.append(data[tag_start:r.pos])
    parts.append(data[r.pos:])
    return parts


def build(parts, rename=None):
    out = bytearray()
    for part in parts:
        if isinstance(part, tuple):
            value = rename(part[1]) if rename else part[1]
            out += value + b"\x00"
        else:
            out += part
    return bytes(out)


def main(argv):
    if len(argv) < 2 or argv[0] not in ("list", "replace"):
        print(__doc__)
        return 2
    mode = argv[0]
    if mode == "replace":
        old, new, files = argv[1].encode(), argv[2].encode(), argv[3:]
    else:
        files = argv[1:]
    failed = False
    for path in files:
        data = open(path, "rb").read()
        try:
            parts = parse(data)
        except (MlodError, ValueError) as error:
            print(f"{path}: skipped, {error}")
            failed = True
            continue
        if build(parts) != data:
            print(f"{path}: skipped, round trip differs")
            failed = True
            continue
        paths = sorted({p[1] for p in parts if isinstance(p, tuple) and p[1]})
        if mode == "list":
            for value in paths:
                print(f"{path}: {value.decode('latin-1')}")
            continue

        def rename(value):
            stripped = value.lstrip(b"\\")
            if stripped.lower().startswith(old.lower()):
                return value[:len(value) - len(stripped)] + new + stripped[len(old):]
            return value

        result = build(parts, rename)
        if result != data:
            open(path, "wb").write(result)
            if build(parse(result)) != result:
                print(f"{path}: rewritten file does not parse back")
                failed = True
            print(f"{path}: rewritten")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
