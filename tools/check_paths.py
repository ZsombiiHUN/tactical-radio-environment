#!/usr/bin/env python3
"""Check that every file path inside the mod (\\z\\tre\\addons\\...) used in scripts, configs, rvmats and
MLOD models points to a file that exists in the repository.

Usage: python tools/check_paths.py
Exit code 1 if a referenced file is missing.
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ADDONS = os.path.join(ROOT, "addons")

PATH_RE = re.compile(rb"\\?z\\tre\\addons\\([A-Za-z0-9_]+)\\([A-Za-z0-9_\\ .\-]+?\.(?:paa|p3d|rvmat|b64|sqf|hpp|inc|wss|ogg|jpg|png|rtm|fxy))", re.I)
TEXT_EXT = {".sqf", ".hpp", ".cpp", ".inc", ".rvmat", ".cfg", ".xml", ".ext", ".p3d"}
# Paths built at runtime with format/%1 or with macros are skipped, they cannot be resolved statically.
SKIP_IF_CONTAINS = (b"%", b"#", b"\\\\")


def index_files():
    files = set()
    for dirpath, _, names in os.walk(ADDONS):
        for name in names:
            rel = os.path.relpath(os.path.join(dirpath, name), ADDONS)
            files.add(rel.replace("/", "\\").lower())
    return files


def main():
    existing = index_files()
    missing = []
    checked = 0
    for dirpath, _, names in os.walk(ADDONS):
        for name in names:
            if os.path.splitext(name)[1].lower() not in TEXT_EXT:
                continue
            path = os.path.join(dirpath, name)
            data = open(path, "rb").read()
            for match in PATH_RE.finditer(data):
                full = match.group(0)
                if any(token in full for token in SKIP_IF_CONTAINS[:2]):
                    continue
                component = match.group(1).decode().lower()
                rest = match.group(2).decode("latin-1").lower()
                checked += 1
                candidate = f"{component}\\{rest}"
                # A .wss/.ogg sound may be shipped as base64 (.b64) and decoded at build time
                alternatives = {candidate, os.path.splitext(candidate)[0] + ".b64"}
                if not alternatives & existing:
                    rel = os.path.relpath(path, ROOT)
                    missing.append(f"{rel}: {full.decode('latin-1')}")
    for line in sorted(set(missing)):
        print("missing:", line)
    print(f"checked {checked} path references, {len(set(missing))} missing")
    return 1 if missing else 0


if __name__ == "__main__":
    sys.exit(main())
