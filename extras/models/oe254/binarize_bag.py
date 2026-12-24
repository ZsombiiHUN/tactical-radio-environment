"""Binarize oe254_bag.p3d from this folder into the sys_gsa addon. Needs HEMTT and Arma 3 Tools.

Worn models need the soldier skeleton, which only binarized models carry themselves. Releases are built without Arma 3
Tools, so the addon holds the binarized bag. An unbinarized one makes the game log "Subskeleton index out of range".

Run from the TRE root: python extras/models/oe254/binarize_bag.py
"""
import os
from pathlib import Path
import struct
import subprocess

NAME = "oe254_bag.p3d"
SOURCE = Path("extras/models/oe254") / NAME
TARGET = Path("addons/sys_gsa/data/oe254") / NAME
PBO = Path(".hemttout/build/addons/tre_sys_gsa.pbo")


def read_from_pbo(data, name):
    pos, start, found = 0, 0, None
    while True:
        end = data.index(b"\0", pos)
        entry = data[pos:end].decode("latin1")
        method, size = struct.unpack_from("<I12xI", data, end + 1)
        pos = end + 21
        if not entry and method == 0x56657273:      # header extension: pairs of strings up to an empty one
            while data[pos]:
                pos = data.index(b"\0", pos) + 1
            pos += 1
        elif not entry:
            break
        else:
            if entry.lower().endswith(name):
                found = start, size
            start += size
    assert found, name + " is not in the PBO"
    return data[pos + found[0]:pos + sum(found)]


def main():
    before = TARGET.read_bytes()
    try:
        TARGET.write_bytes(SOURCE.read_bytes())
        subprocess.run([os.environ.get("HEMTT", "hemtt"), "build", "--just", "sys_gsa"], check=True)
        model = read_from_pbo(PBO.read_bytes(), NAME)
        assert model[:4] == b"ODOL", "not binarized: are Arma 3 Tools installed?"
        before = model
    finally:
        TARGET.write_bytes(before)
    print(TARGET, len(before) // 1024, "KiB")


if __name__ == "__main__":
    main()
