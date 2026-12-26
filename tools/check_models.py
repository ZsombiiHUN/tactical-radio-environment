"""Verify that the signed HEMTT release contains every addon model as ODOL."""

import argparse
import hashlib
import json
import os
import struct
import subprocess
import sys
from pathlib import Path

CACHE = Path("extras/models/odol")
MANIFEST = CACHE / "manifest.json"


def sources():
    return {
        (f"tre_{addon.name.lower()}.pbo", path.relative_to(addon).as_posix().lower()): path
        for addon in Path("addons").iterdir() if addon.is_dir()
        for path in addon.rglob("*") if path.suffix.lower() == ".p3d"
    }


def models(data):
    """Read the PBO directory, then inspect models at their payload offsets."""
    pos = offset = 0
    entries = []
    while True:
        end = data.index(b"\0", pos)
        name = data[pos:end].decode("latin1").lower().replace("\\", "/")
        method, size = struct.unpack_from("<I12xI", data, end + 1)
        pos = end + 21
        if not name and method == 0x56657273:  # Vers header, then key/value strings
            while data[pos]:
                pos = data.index(b"\0", pos) + 1
            pos += 1
        elif not name:
            break
        else:
            if name.endswith(".p3d"):
                entries.append((name, offset, size, method))
            offset += size

    if pos + offset > len(data):
        raise ValueError("truncated PBO")
    for name, start, size, method in entries:
        if method:
            raise ValueError(f"{name}: unsupported packing method {method:#x}")
        yield name, data[pos + start:pos + start + size]


def verify():
    expected = sources()
    if not expected:
        sys.exit("No source models found. Run from the TRE root.")

    errors = []
    result = {}
    for pbo in sorted(Path(".hemttout/release/addons").glob("*.pbo")):
        for name, model in models(pbo.read_bytes()):
            path = expected.pop((pbo.name.lower(), name), None)
            if not model.startswith(b"ODOL"):
                errors.append(f"{pbo.name}/{name}: expected ODOL, got {model[:4]!r}")
            elif path is None:
                errors.append(f"Unexpected model: {pbo.name}/{name}")
            else:
                result[path] = model
    errors.extend(f"Missing model: {pbo}/{name}" for pbo, name in sorted(expected))
    if errors:
        sys.exit("\n".join(errors))
    print(f"Verified {len(result)} binarized models")
    return result


def manifest():
    hashes = {}
    for root in (Path("addons"), CACHE):
        for path in root.rglob("*"):
            ext = path.suffix.lower()
            if ext in {".p3d", ".cfg", ".rvmat"}:
                data = path.read_bytes()
                if ext != ".p3d":
                    data = data.replace(b"\r\n", b"\n")
                hashes[path.as_posix()] = hashlib.sha256(data).hexdigest()
    return hashes


def release():
    subprocess.run([os.environ.get("HEMTT", "hemtt"), "release", "--no-archive"], check=True)
    return verify()


def refresh():
    for source, model in release().items():
        if source.read_bytes().startswith(b"MLOD"):
            target = CACHE / source.relative_to("addons")
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(model)
    MANIFEST.write_text(json.dumps(manifest(), indent=2, sort_keys=True) + "\n", encoding="utf-8")


def cached_release():
    current = manifest()
    saved = json.loads(MANIFEST.read_text(encoding="utf-8"))
    if current != saved:
        for path in sorted(current.keys() | saved.keys()):
            if current.get(path) != saved.get(path):
                print(f"Changed model file: {path}", file=sys.stderr)
        sys.exit("Run python tools/check_models.py --refresh with Arma 3 Tools.")
    originals = {}
    try:
        for path in sources().values():
            data = path.read_bytes()
            if data.startswith(b"MLOD"):
                model = (CACHE / path.relative_to("addons")).read_bytes()
                originals[path] = data
                path.write_bytes(model)
        release()
    finally:
        for path, data in originals.items():
            path.write_bytes(data)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--refresh", action="store_true", help="Build with Arma 3 Tools and refresh CI models")
    mode.add_argument("--cached-release", action="store_true", help="Build using the checked-in ODOLs")
    args = parser.parse_args()
    if args.refresh:
        refresh()
    elif args.cached_release:
        cached_release()
    else:
        verify()
