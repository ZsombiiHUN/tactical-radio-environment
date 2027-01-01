#!/bin/bash
cd "$(dirname "$0")"; "/c/Program Files/Blender Foundation/Blender 5.3/blender.exe" -b --factory-startup -P ${S:-build.py} -- "$@" 2>&1 | grep -E "CHECK|Error|error|Trace|File|line" | tail -40
