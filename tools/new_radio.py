#!/usr/bin/env python3
"""Starts a new radio from a copy of an existing one: a complete, working addon to change from there.

    python3 tools/new_radio.py prc999 --display "AN/PRC-999" [--template bf888s] [--dry-run]

It
  - copies addons/sys_<template> to addons/sys_<name>, renaming the template's identifiers in file names and text
    (sys_bf888s -> sys_prc999, ACRE_BF888S -> ACRE_PRC999, NAME_BF888S -> NAME_PRC999, ...);
  - for a single-channel template whose squelch comes from the channel, replaces the copied reception function
    (radio/fnc_handleMultipleTransmissions.sqf) by one that calls the shared tre_sys_radio_fnc_filterTransmissions;
  - adds the radio to the radio supply crate (its own CfgVehicles.hpp), docs/wiki/class-names.md, the docs sidebar
    with a page docs/wiki/radios/<name>.md, and the propagation test's radio table;
  - sets the display name (#define NAME_<NAME> of script_component.hpp), when the template has one.

The copy keeps the template's model, pictures, panel, presets, sound (tre_soundModel) and arsenal stats: change
them next, see docs/wiki/frameworks/creating-new-radio.md, then run tools/radio_checker.py and
tools/radio_stats_checker.py.
"""

import argparse
import os
import re
import shutil
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ADDONS = os.path.join(ROOT, "addons")
CLASS_NAMES_DOC = os.path.join(ROOT, "docs", "wiki", "class-names.md")
SIDEBAR = os.path.join(ROOT, "docs", "_data", "sidebar.yml")
RADIO_DOCS = os.path.join(ROOT, "docs", "wiki", "radios")
PROPAGATION_TEST = os.path.join(ROOT, "extensions", "tests", "tre_propagation_test.cpp")

TEXT_EXTENSIONS = (".hpp", ".sqf", ".cpp", ".xml", ".rvmat", ".h", ".inc", ".txt", ".md")
NAME_RE = re.compile(r"^[a-z][a-z0-9]{2,15}$")

RECEPTION = """#include "..\\script_component.hpp"
/*
 * Author: TRE contributors
 * Which of the transmissions reaching the radio can be heard: the shared reception logic
 * (tre_sys_radio_fnc_filterTransmissions) on the current channel.
 *
 * Arguments:
 * 0: Unique radio ID <STRING>
 * 1: Event: "handleMultipleTransmissions" <STRING> (Unused)
 * 2: Transmissions reaching the radio, [unit, transmitting radio ID, [signal 0..1, dBm], plugin params] <ARRAY>
 * 3: Radio data <HASH> (Unused)
 * 4: Remote call <BOOL> (Unused)
 *
 * Return Value:
 * Hearable transmissions <ARRAY>
 *
 * Example:
 * ["ACRE_{CLASS}_ID_1", "handleMultipleTransmissions", []] call tre_sys_{name}_fnc_handleMultipleTransmissions
 *
 * Public: No
 */

params ["_radioId", "", "_radios"];

if !([_radioId] call EFUNC(sys_radio,canUnitReceive)) exitWith { [] };
if (SCRATCH_GET_DEF(_radioId,"PTTDown",false) && {!EGVAR(sys_core,fullDuplex)}) exitWith { [] };

private _channel = [_radioId, "getCurrentChannelData"] call EFUNC(sys_data,dataEvent);
// The squelch level: CfgAcreComponents tre_squelchBase plus the squelch of the stored channel (dBm)
private _channelNumber = [_radioId, "getCurrentChannel"] call EFUNC(sys_data,dataEvent);
private _channels = [_radioId, "getState", "channels"] call EFUNC(sys_data,dataEvent);
private _storedChannel = HASHLIST_SELECT(_channels,_channelNumber);
private _squelch = SQUELCH_BASE + HASH_GET(_storedChannel,"squelch");

[_radioId, _radios, _channel, _squelch] call EFUNC(sys_radio,filterTransmissions)
"""

CRATE = """class CfgVehicles {
    class NATO_Box_Base;
    // The radio supply crate of sys_radio (addons/sys_radio/CfgVehicles.hpp)
    class ACRE_RadioSupplyCrate: NATO_Box_Base {
        class TransportItems {
            MACRO_ADDITEM({CLASS},10);
        };
    };
};
"""

PAGE = """---
title: {display}
---

{display}: describe the radio here.

## Mission Editor Reference

### Adding radio to unit/object cargo inventory space

**Class name: `{CLASS}`**

Can be added using the following methods.

**To a unit's inventory:**

- unit [addItem](https://community.bistudio.com/wiki/addItem){{:target="_blank"}} "{CLASS}";
- unit [addItemToVest](https://community.bistudio.com/wiki/addItemToVest){{:target="_blank"}} "{CLASS}";
- unit [addItemToUniform](https://community.bistudio.com/wiki/addItemToUniform){{:target="_blank"}} "{CLASS}";
- unit [addItemToBackpack](https://community.bistudio.com/wiki/addItemToBackpack){{:target="_blank"}} "{CLASS}";

**To an object's cargo inventory:**

- object [addItemCargo](https://community.bistudio.com/wiki/addItemCargo){{:target="_blank"}} ["{CLASS}",1];
- object [addItemCargoGlobal](https://community.bistudio.com/wiki/addItemCargoGlobal){{:target="_blank"}} ["{CLASS}",1];
"""


def read(path):
    with open(path, encoding="utf-8") as file:
        return file.read()


class Scaffold:
    def __init__(self, name, template, display, dry_run):
        self.name = name
        self.template = template
        self.display = display
        self.dry_run = dry_run
        self.source = os.path.join(ADDONS, "sys_" + template)
        self.target = os.path.join(ADDONS, "sys_" + name)
        self.radio = "ACRE_" + name.upper()
        self.template_radio = "ACRE_" + template.upper()
        self.notes = []

    def write(self, path, text):
        print("  write  " + os.path.relpath(path, ROOT))
        if not self.dry_run:
            os.makedirs(os.path.dirname(path), exist_ok=True)
            with open(path, "w", encoding="utf-8", newline="\n") as file:
                file.write(text)

    def rename(self, text):
        """The template's identifiers in a text: sys_<template> in any case, then the name alone, upper and lower case."""
        text = re.sub(r"sys_" + re.escape(self.template), "sys_" + self.name, text, flags=re.IGNORECASE)
        text = re.sub(r"(?<![A-Za-z0-9])" + re.escape(self.template.upper()), self.name.upper(), text)
        text = re.sub(r"(?<![A-Za-z0-9])" + re.escape(self.template), self.name, text)
        return text

    def copy(self):
        print("Copying {} to {}".format(os.path.relpath(self.source, ROOT), os.path.relpath(self.target, ROOT)))
        for directory, _, files in os.walk(self.source):
            for file_name in files:
                source = os.path.join(directory, file_name)
                relative = os.path.relpath(source, self.source)
                target = os.path.join(self.target, self.rename(relative))
                if file_name == "$PBOPREFIX$" or file_name.lower().endswith(TEXT_EXTENSIONS):
                    self.write(target, self.rename(read(source)))
                else:
                    print("  copy   " + os.path.relpath(target, ROOT))
                    if not self.dry_run:
                        os.makedirs(os.path.dirname(target), exist_ok=True)
                        shutil.copyfile(source, target)

    def template_value(self, key):
        match = re.search(r"^\s*" + key + r"\s*=\s*([^;]+);", read(os.path.join(self.source, "CfgAcreRadios.hpp")), re.MULTILINE)
        return match.group(1).strip().strip('"') if match else None

    def reception(self):
        path = os.path.join(self.target, "radio", "fnc_handleMultipleTransmissions.sqf")
        if self.template_value("tre_receivers") not in (None, "1"):
            self.notes.append("The template has several receivers: its reception function is kept as copied.")
            return
        if self.template_value("tre_squelchSource") != "channel" or not os.path.exists(path.replace(self.target, self.source)):
            self.notes.append("The template's squelch does not come from the channel: its reception function is kept as copied.")
            return
        base = self.template_value("tre_squelchBase")
        print("Reception: tre_sys_radio_fnc_filterTransmissions, squelch base {} dBm".format(base))
        self.write(path, RECEPTION.replace("{CLASS}", self.name.upper()).replace("{name}", self.name))
        header = os.path.join(self.target, "script_component.hpp")
        text = read(header) if not self.dry_run else self.rename(read(os.path.join(self.source, "script_component.hpp")))
        if "SQUELCH_BASE" not in text:
            text = text.rstrip("\n") + "\n\n// The squelch level of fnc_handleMultipleTransmissions (dBm), same as CfgAcreComponents tre_squelchBase\n" \
                "#define SQUELCH_BASE ({})\n".format(base)
            self.write(header, text)

    def display_name(self):
        header = os.path.join(self.target, "script_component.hpp")
        text = read(header) if not self.dry_run else self.rename(read(os.path.join(self.source, "script_component.hpp")))
        define = "NAME_" + self.name.upper()
        if re.search(r"^#define " + define + r"\b", text, re.MULTILINE):
            self.write(header, re.sub(r"^(#define " + define + r") .*$", r"\1 " + self.display, text, flags=re.MULTILINE))
        else:
            self.notes.append("Set the display name: the template has no #define {}, see its CfgWeapons and stringtable.".format(define))

    def crate(self):
        if os.path.exists(os.path.join(self.source, "CfgVehicles.hpp")):
            self.notes.append("The template has a CfgVehicles.hpp: add {} to ACRE_RadioSupplyCrate yourself "
                              "(MACRO_ADDITEM, see addons/sys_prc163/CfgVehicles.hpp).".format(self.radio))
            return
        self.write(os.path.join(self.target, "CfgVehicles.hpp"), CRATE.replace("{CLASS}", self.radio))
        config = os.path.join(self.target, "config.cpp")
        text = read(config) if not self.dry_run else self.rename(read(os.path.join(self.source, "config.cpp")))
        text = text.replace('#include "CfgWeapons.hpp"\n', '#include "CfgWeapons.hpp"\n#include "CfgVehicles.hpp"\n', 1)
        if '"tre_sys_radio"' not in text:
            self.notes.append("config.cpp: add \"tre_sys_radio\" to requiredAddons, the radio supply crate is defined there.")
        self.write(config, text)

    def docs(self):
        text = read(CLASS_NAMES_DOC)
        entry = "- `{}` - {}\n".format(self.radio, self.display)
        anchor = "- `{}` - ".format(self.template_radio)
        if entry not in text and anchor in text:
            line_end = text.index("\n", text.index(anchor)) + 1
            self.write(CLASS_NAMES_DOC, text[:line_end] + entry + text[line_end:])
        page_name = self.page_name
        self.write(os.path.join(RADIO_DOCS, page_name + ".md"), PAGE.format(display=self.display, CLASS=self.radio))
        sidebar = read(SIDEBAR)
        items = list(re.finditer(r"\n    - title: [^\n]*\n      url: /wiki/radios/[^\n]*\n      output: web, pdf\n", sidebar))
        if items:
            item = "\n    - title: {}\n      url: /wiki/radios/{}\n      output: web, pdf\n".format(self.display, page_name)
            end = items[-1].end()
            self.write(SIDEBAR, sidebar[:end] + item + sidebar[end:])

    def propagation(self):
        text = read(PROPAGATION_TEST)
        row = re.search(r'^(\s*\{"[^"]*",\s*)"' + self.template_radio + r'"(,[^\n]*)$', text, re.MULTILINE)
        if row is None:
            self.notes.append("Add {} to kRadios of extensions/tests/tre_propagation_test.cpp.".format(self.radio))
            return
        new_row = '    {{"{} (template values)", "{}"{}'.format(self.display, self.radio, row.group(2))
        self.write(PROPAGATION_TEST, text[:row.end()] + "\n" + new_row + text[row.end():])
        self.notes.append("extensions/tests/tre_propagation_test.cpp: the {} row has the template's frequency, power, "
                          "antenna gain and sensitivity; update it with the arsenal stats.".format(self.radio))

    def run(self):
        if not NAME_RE.match(self.name):
            sys.exit("The name is 3-16 lowercase letters and digits, starting with a letter: prc999, not {}".format(self.name))
        if not os.path.isdir(self.source):
            sys.exit("No template addons/sys_{}".format(self.template))
        if os.path.exists(self.target):
            sys.exit("addons/sys_{} exists already".format(self.name))
        self.page_name = re.sub(r"[^a-z0-9]+", "-", self.display.lower()).strip("-")
        if not self.page_name:
            sys.exit("The display name needs at least one ASCII letter or digit")
        page = os.path.join(RADIO_DOCS, self.page_name + ".md")
        if os.path.lexists(page) or "/wiki/radios/" + self.page_name in read(SIDEBAR).split():
            sys.exit("Radio documentation already exists for " + self.page_name)
        self.copy()
        self.reception()
        self.display_name()
        self.crate()
        self.docs()
        self.propagation()
        print("\nNew radio {} ({}){}".format(self.radio, self.display, ", dry run: nothing written" if self.dry_run else ""))
        for note in self.notes:
            print("- " + note)
        print("""- Next: model and pictures (data files), presets (fnc_presetInformation), arsenal stats and tre_* properties
  (CfgWeapons), receiver (CfgAcreRadios), panel, stringtable texts, the docs page.
- Its own sound: a RadioModel and RadioCharacter in extensions/src/ACRE2Core/RadioVoice.h/.cpp, then tre_soundModel.
- Check: python3 tools/radio_checker.py && python3 tools/radio_stats_checker.py && hemtt check
- Guide: docs/wiki/frameworks/creating-new-radio.md""")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("name", help="lowercase addon name without sys_, e.g. prc999 (class ACRE_PRC999)")
    parser.add_argument("--display", required=True, help='display name, e.g. "AN/PRC-999"')
    parser.add_argument("--template", default="bf888s", help="radio addon to copy, without sys_ (default: bf888s, the "
                        "simplest single-channel radio; prc152 for a full menu radio, prc163 for a multi-channel one)")
    parser.add_argument("--dry-run", action="store_true", help="list what it would write, write nothing")
    arguments = parser.parse_args()
    Scaffold(arguments.name, arguments.template.lower(), arguments.display, arguments.dry_run).run()


if __name__ == "__main__":
    main()
