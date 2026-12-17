#!/usr/bin/env python3
"""Checks that every radio sound on the headset is turned down while the headset is lowered (issue #87).

A lowered headset must make all of a radio's headset audio quieter: voices, the receiver noise of jamming, key-up and
end sounds. The scaling lives in one function, tre_sys_core_fnc_headsetVolume. Jamming noise once sent the radio's
volume straight to the plugin and stayed loud with the headset down.

Rule: an SQF file that takes a radio's volume (the "getVolume" data event) and itself hands audio to the plugin
(callRemoteProcedure) or the sound engine (sys_sounds playSound), must call headsetVolume. Files that only pass the
volume on to a function that already applies it (playRadioSound) are fine. fnc_playRadioSound itself must call it.

Files that play radio audio that is never on the headset can be listed in EXEMPT with the reason.
Run: python3 tools/headset_volume_checker.py [repo root]
"""

import os
import re
import sys

ADDONS = "addons"

# Reads a radio's volume
VOLUME_SOURCE = re.compile(r'"getVolume"')
# Hands audio to the plugin or to Arma's sound engine
AUDIO_SINK = re.compile(r'callRemoteProcedure|\bsys_sounds\s*,\s*playSound\b|tre_sys_sounds_fnc_playSound')
# Applies the lowered-headset volume
HEADSET_SCALING = re.compile(r'\bheadsetVolume\b')

# Files that must apply the scaling whatever they contain (entry points other files rely on)
REQUIRED = {
    "addons/sys_radio/fnc_playRadioSound.sqf": "plays every radio sound (key-up, end, own PTT beep) for all radios",
    "addons/sys_jamming/fnc_noisePFH.sqf": "plays the receiver noise of jammed radios",
    "addons/sys_core/fnc_speaking.sqf": "sets the volume of every voice heard on a radio",
}

# path -> reason the file's radio audio is never on the headset
EXEMPT = {
}


def strip_comments(text):
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    return re.sub(r"//[^\n]*", "", text)


def check(root):
    errors = []
    seen = set()
    for folder, _, files in os.walk(os.path.join(root, ADDONS)):
        for name in files:
            if not name.endswith(".sqf"):
                continue
            path = os.path.join(folder, name)
            rel = os.path.relpath(path, root).replace(os.sep, "/")
            with open(path, encoding="utf-8", errors="replace") as f:
                code = strip_comments(f.read())
            scaled = HEADSET_SCALING.search(code) is not None
            if rel in REQUIRED:
                seen.add(rel)
                if not scaled:
                    errors.append(f"{rel}: {REQUIRED[rel]}, but does not call headsetVolume")
                continue
            if rel in EXEMPT or scaled:
                continue
            if VOLUME_SOURCE.search(code) and AUDIO_SINK.search(code):
                errors.append(f"{rel}: reads a radio's volume and plays audio, but does not call headsetVolume "
                              "(a lowered headset would not make it quieter)")
    for rel in sorted(set(REQUIRED) - seen):
        errors.append(f"{rel}: missing (update REQUIRED in tools/headset_volume_checker.py)")
    for rel in sorted(EXEMPT):
        if not os.path.isfile(os.path.join(root, rel)):
            errors.append(f"{rel}: in EXEMPT but missing")
    return errors


def main():
    root = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
    errors = check(root)
    for e in errors:
        print(f"ERROR: {e}")
    if errors:
        print(f"{len(errors)} file(s) play headset radio audio that a lowered headset does not turn down")
        return 1
    print("Headset volume: all radio audio paths apply the lowered headset volume")
    return 0


if __name__ == "__main__":
    sys.exit(main())
