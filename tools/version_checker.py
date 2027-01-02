#!/usr/bin/env python3
"""Checks that the mod and the extensions have the same version, and that a release tag belongs to it.

Usage: python tools/version_checker.py [tag]    (for example v1.2.1 or v1.2.1-rc.1)
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FILES = {
    "addons/main/script_version.hpp": ("MAJOR", "MINOR", "PATCHLVL", "BUILD"),
    "extensions/src/ACRE2Shared/version.h": ("ACRE_VERSION_MAJOR", "ACRE_VERSION_MINOR", "ACRE_VERSION_SUBMINOR", "ACRE_VERSION_BUILD"),
}


def read_version(path, names):
    with open(os.path.join(ROOT, path), encoding="utf-8") as file:
        defines = dict(re.findall(r"^#define\s+(\w+)\s+(\d+)\s*$", file.read(), re.M))
    missing = [name for name in names if name not in defines]
    if missing:
        sys.exit(f"{path}: no number for {', '.join(missing)}")
    return tuple(int(defines[name]) for name in names)


def main():
    if len(sys.argv) > 2:
        sys.exit(__doc__)
    versions = {path: read_version(path, names) for path, names in FILES.items()}
    for path, version in versions.items():
        print(f"{path}: {'.'.join(map(str, version))}")
    if len(set(versions.values())) != 1:
        sys.exit("The versions differ. The plugin would report a wrong version to every player.")

    if len(sys.argv) == 2:
        tag = sys.argv[1]
        match = re.fullmatch(r"v(\d+)\.(\d+)\.(\d+)(-[0-9A-Za-z.]+)?", tag)
        if not match:
            sys.exit(f"{tag} is not a release tag like v1.2.1 or v1.2.1-rc.1")
        version = next(iter(versions.values()))
        if tuple(map(int, match.groups()[:3])) != version[:3]:
            sys.exit(f"The tag {tag} does not belong to version {'.'.join(map(str, version))}")
        notes = f".github/release-notes/{tag}.md"
        if not os.path.isfile(os.path.join(ROOT, notes)):
            sys.exit(f"{notes} is missing")
    print("Version is fine")


if __name__ == "__main__":
    main()
