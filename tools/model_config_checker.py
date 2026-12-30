#!/usr/bin/env python3
"""Checks that TRE's main config has a complete CfgModels/Default class.

TRE's models are released unbinarized. Once any loaded mod has a CfgModels in its main config, the game looks up the
model config of every such model there, and falls back to "Default". When a map or mod brings that class empty (Yulakia
did) and TRE does not fill it in, every radio shows "No entry 'bin\\config.bin/CfgModels/default.sections'" (#166).

Run: python3 tools/model_config_checker.py [repo root]
"""

import os
import re
import sys

CONFIG = "addons/main/config.cpp"
MODELS = "addons/main/CfgModels.hpp"
REQUIRED = {"sections": r"sections\s*\[\s*\]\s*=\s*\{", "sectionsInherit": r"sectionsInherit\s*=", "skeletonName": r"skeletonName\s*="}


def read(root, path):
    """The file without comments, or nothing if it is gone"""
    try:
        with open(os.path.join(root, path), encoding="utf-8", errors="replace") as file:
            text = file.read()
    except FileNotFoundError:
        return ""
    return re.sub(r'"(?:[^"]|"")*"|/\*.*?\*/|//[^\n]*', lambda m: m[0] if m[0][0] == '"' else " ", text, flags=re.S)


def body(text, name):
    """What is between the braces of a class directly in the given text, or None"""
    depth = 0
    start = None
    for match in re.finditer(r'"(?:[^"]|"")*"|class\s+(\w+)[^{};]*\{|[{}]', text):
        token = match[0]
        if token[-1] == "{":
            if depth == 0 and (match[1] or "").lower() == name.lower():
                start = match.end()
            depth += 1
        elif token == "}":
            depth -= 1
            if depth == 0 and start is not None:
                return text[start:match.start()]
    return None


def check(root):
    """Returns the problems found"""
    if not re.search(r'^\s*#include\s+"CfgModels\.hpp"', read(root, CONFIG), re.M | re.I):
        return [f"{CONFIG} does not include CfgModels.hpp"]
    models = body(read(root, MODELS), "CfgModels")
    default = None if models is None else body(models, "Default")
    if default is None:
        return [f"{MODELS} has no class CfgModels/Default"]
    return [f"{MODELS}: CfgModels/Default does not set {name}" for name, pattern in REQUIRED.items()
            if not re.search(r"(?<!\w)" + pattern, default, re.I)]


def main():
    root = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
    problems = check(root)
    for problem in problems:
        print(f"ERROR: {problem}. Radios show config errors next to mods with an incomplete CfgModels, see #166")
    print(f"Checked the default model config, {len(problems)} problems")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
