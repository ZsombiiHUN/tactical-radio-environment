#!/usr/bin/env python3
"""Checks that every vehicle radio rack and intercom in the configs is complete.

In a config, "class AcreRacks {" in a vehicle that inherits from another one starts from nothing: the racks of the
parent are gone, not extended. A Rack_1 in it that only sets allowedPositions then has no rack type and no radio, and
the vehicle is silently left without one. That happened to ten Spearhead 1944 tank families.

Rule: a rack or intercom class without a parent class must set everything a rack needs itself (mountedRadio is
optional: a rack can be empty). One that means to change only a few
values must inherit, on both levels: "class AcreRacks: AcreRacks { class Rack_1: Rack_1 { ... } }".

Run: python3 tools/rack_checker.py [repo root]
"""

import os
import re
import sys

REQUIRED = {
    "acreracks": ("displayname", "shortname", "componentname", "allowedpositions"),
    "acreintercoms": ("displayname", "shortname", "allowedpositions"),
}

# (file, vehicle class) -> reason. Changing a class another mod already gives racks to extends those racks, also without
# inheriting. Only the mod itself can tell, so such a class must be checked in the game once.
EXEMPT = {
    ("addons/compat_sog/CfgVehicles.hpp", "vn_wheeled_m54_base"): "taken over from ACRE2, not checked with the SOG DLC",
    ("addons/compat_sog/CfgVehicles.hpp", "vn_wheeled_m151_base"): "taken over from ACRE2, not checked with the SOG DLC",
}

TOKEN = re.compile(r'"(?:[^"]|"")*"|class\s+(\w+)\s*(?::\s*(\w+)\s*)?(\{|;)|(\w+)\s*(?:\[\s*\])?\s*\+?=|[{}]')


def strip_comments(text):
    """Blanks comments out, keeping line breaks and strings"""
    return re.sub(r'"(?:[^"]|"")*"|/\*.*?\*/|//[^\n]*',
                  lambda m: m[0] if m[0][0] == '"' else re.sub(r"[^\n]", " ", m[0]), text, flags=re.S)


def check_text(text):
    """Returns (problems as (line, vehicle class, message), number of racks and intercoms seen)"""
    text = strip_comments(text)
    problems = []
    seen = 0
    stack = []  # one entry per open brace: (class name or None, parent, line, keys)
    for match in TOKEN.finditer(text):
        token = match[0]
        if match[1]:
            if match[3] == "{":
                stack.append((match[1], match[2], text.count("\n", 0, match.start()) + 1, set()))
        elif match[4]:
            if stack:
                stack[-1][3].add(match[4].lower())
        elif token == "{":
            stack.append((None, None, 0, set()))
        elif token == "}" and stack:
            name, parent, line, keys = stack.pop()
            group, group_parent = stack[-1][:2] if stack else (None, None)
            required = REQUIRED.get((group or "").lower())
            if not name or not required:
                continue
            seen += 1
            vehicle = stack[-2][0] if len(stack) > 1 else None
            missing = [key for key in required if key not in keys]
            if not parent and missing:
                problems.append((line, vehicle, f"{name} inherits nothing and does not set {', '.join(missing)}"))
            elif parent and parent.lower() == name.lower() and not group_parent:
                problems.append((line, vehicle, f"{name} inherits from the parent vehicle, but the {group} around it does not"))
    return problems, seen


def main():
    root = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
    errors = 0
    seen = 0
    for folder, _, files in os.walk(os.path.join(root, "addons")):
        for name in sorted(files):
            if not name.lower().endswith((".hpp", ".cpp", ".inc")):
                continue
            path = os.path.join(folder, name)
            with open(path, encoding="utf-8", errors="replace") as file:
                problems, count = check_text(file.read())
            seen += count
            relative = os.path.relpath(path, root).replace(os.sep, "/")
            for line, vehicle, message in problems:
                if (relative, vehicle) in EXEMPT:
                    continue
                errors += 1
                print(f"ERROR: {relative}:{line}: {vehicle}: {message}")
    if not seen:
        print("ERROR: no racks found, the checker needs an update")
        return 1
    print(f"Checked {seen} racks and intercoms, {errors} problems")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
