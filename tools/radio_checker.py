#!/usr/bin/env python3
"""Checks that every radio is wired up completely, the things a new radio most easily misses:

  - every handler of the radio's Interfaces (CfgAcreRadios.hpp) is a function of its addon, compiled by PREP;
  - the radio implements every required event that the framework has no default handler for
    (addons/sys_data/CfgAcreInterface.hpp), and a multi-channel radio (tre_receivers > 1) the receiver events;
  - its CfgWeapons tre_soundModel is a voice model of the plugin (extensions/src/ACRE2Core/RadioVoice.h);
  - its TRE radio framework properties (tre_gesture, tre_audioPaths, tre_racks, ...) are valid
    (docs/wiki/frameworks/creating-new-radio.md);
  - it is in the radio supply crate and in the class name list of the docs.

The radios are the CfgWeapons classes with arsenal stats (see tools/radio_stats_checker.py).
Run from anywhere: python3 tools/radio_checker.py
"""

import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ADDONS = os.path.join(ROOT, "addons")
INTERFACES_CONFIG = os.path.join(ADDONS, "sys_data", "CfgAcreInterface.hpp")
RADIO_VOICE = os.path.join(ROOT, "extensions", "src", "ACRE2Core", "RadioVoice.h")
RACKS_CONFIG = os.path.join(ADDONS, "sys_rack", "CfgVehicles.hpp")
ANTENNAS_CONFIG = os.path.join(ADDONS, "sys_antenna", "CfgAcreComponents.hpp")
CLASS_NAMES_DOC = os.path.join(ROOT, "docs", "wiki", "class-names.md")

INTERFACES = ("CfgAcreDataInterface", "CfgAcreTransmissionInterface", "CfgAcreInteractInterface",
              "CfgAcrePhysicalInterface")
# Events the framework calls on a radio with more than one receiver (tre_sys_radio_fnc_receiverCount)
RECEIVER_EVENTS = ("getReceiveChannelData", "getTransmitChannel")
# Required events that only the radio's own code sends: a radio that does not use them needs no handler
OWN_EVENTS = ("setStateCritical",)
NOT_VOICE_MODELS = ("vehicleSpeaker", "count")
GESTURES = ("", "headset")
CHANNEL_NAME_FIELDS = ("name", "label", "description")
STAT = "arsenalStats."

TOKEN_RE = re.compile(r'"(?:[^"]|"")*"|[{}:;=,\[\]]|[^\s{}:;=,\[\]"]+')


def read(path):
    with open(path, encoding="utf-8") as file:
        return file.read()


def strip(source):
    """Source without comments and preprocessor lines."""
    source = re.sub(r"/\*.*?\*/", "", source, flags=re.DOTALL)
    source = re.sub(r"//[^\n]*", "", source)
    lines = []
    continued = False
    for line in source.split("\n"):
        directive = continued or line.lstrip().startswith("#")
        continued = directive and line.rstrip().endswith("\\")
        lines.append("" if directive else line)
    return "\n".join(lines)


class ConfigClass:
    def __init__(self, name, parent=None):
        self.name = name
        self.parent = parent
        self.classes = {}
        self.values = {}


def parse(source):
    """A config file as nested ConfigClass objects. Values: strings, numbers as text, or lists of them.
    Macros are kept as text, unexpanded."""
    # EGVAR(arsenalStats,range)[] = ...: a key with a comma, kept as arsenalStats.range
    source = re.sub(r"EGVAR\((\w+),(\w+)\)", r"\1.\2", strip(source))
    tokens = TOKEN_RE.findall(source)
    root = ConfigClass("")
    position = 0

    def value():
        nonlocal position
        if tokens[position] == "{":
            position += 1
            items = []
            while tokens[position] != "}":
                if tokens[position] == ",":
                    position += 1
                    continue
                items.append(value())
            position += 1
            return items
        parts = []
        depth = 0
        while depth > 0 or tokens[position] not in (";", ",", "}"):
            depth += tokens[position].count("(") - tokens[position].count(")")
            parts.append(tokens[position])
            position += 1
        text = " ".join(parts)
        if text.startswith('"') and text.endswith('"'):
            return text[1:-1].replace('""', '"')
        return text

    def body(target):
        nonlocal position
        while position < len(tokens) and tokens[position] != "}":
            token = tokens[position]
            if token == ";":
                position += 1
            elif token == "class":
                name = tokens[position + 1]
                position += 2
                parent = None
                if tokens[position] == ":":
                    parent = tokens[position + 1]
                    position += 2
                if tokens[position] == "{":
                    position += 1
                    child = target.classes.get(name) or ConfigClass(name, parent)
                    child.parent = parent or child.parent
                    target.classes[name] = child
                    body(child)
                    position += 1  # }
                else:
                    target.classes.setdefault(name, ConfigClass(name, parent))
            else:
                name = token
                position += 1
                if tokens[position] == "[":
                    position += 2  # []
                if tokens[position] == "=":
                    position += 1
                    target.values[name] = value()
                else:
                    # a macro call (MACRO_ADDITEM(...), RADIO_ID_LIST(...)): skip its arguments
                    depth = name.count("(") - name.count(")")
                    while position < len(tokens) and depth > 0:
                        depth += tokens[position].count("(") - tokens[position].count(")")
                        position += 1

    body(root)
    return root


def lookup(scope, path):
    """A class by its path ("CfgAcreComponents/ACRE_PRC152") in a parsed file, or None."""
    for name in path.split("/"):
        scope = scope.classes.get(name) if scope else None
    return scope


def inherited(container, name, attribute):
    """A value or nested class of a class, following inheritance within the same container."""
    seen = set()
    while name and name not in seen:
        seen.add(name)
        config = container.classes.get(name)
        if config is None:
            return None
        if attribute in config.values:
            return config.values[attribute]
        if attribute in config.classes and (config.classes[attribute].values or config.classes[attribute].classes):
            return config.classes[attribute]
        name = config.parent
    return None


def interface_events():
    """{interface: {event: required with no default handler}} of DefaultRadioInterface, inheritance resolved."""
    root = parse(read(INTERFACES_CONFIG))
    events = {}
    for interface in INTERFACES:
        container = root.classes.get(interface)
        if container is None:
            continue
        chain = []
        name = "DefaultRadioInterface"
        while name and name in container.classes:
            chain.append(container.classes[name])
            name = container.classes[name].parent
        events[interface] = {}
        for config in reversed(chain):
            for event, entry in config.classes.items():
                if event.startswith("Default"):
                    continue
                values = {}
                link = entry
                while link is not None:
                    for key, item in link.values.items():
                        values.setdefault(key, item)
                    link = config.classes.get(link.parent) or (chain[-1].classes.get(link.parent) if link.parent else None)
                    if link is entry:
                        break
                handler = values.get("handler", "")
                events[interface][event] = values.get("required", "0") == "1" and handler in ("", "QFUNC(handleSetData)")
    return events


def voice_models():
    source = read(RADIO_VOICE)
    enum = re.search(r"enum class RadioModel[^{]*\{(.*?)\};", source, re.DOTALL)
    models = {}
    for name, number in re.findall(r"^\s*(\w+)\s*=\s*(\d+)", enum.group(1), re.MULTILINE):
        models[int(number)] = name
    return models


def prepped_functions(addon):
    """Functions an addon compiles: PREP(x), and PREP_MODULE(folder, x) of the folders it PREPs."""
    functions = set()
    prep = os.path.join(addon, "XEH_PREP.hpp")
    if not os.path.exists(prep):
        return functions
    source = strip(read(prep))
    functions.update(name.lower() for name in re.findall(r"\bPREP\((\w+)\)", source))
    for folder in re.findall(r"\bPREP_FOLDER\((\w+)\)", source):
        folder_prep = os.path.join(addon, folder, "__PREP__.sqf")
        if os.path.exists(folder_prep):
            for module, name in re.findall(r"\bPREP_MODULE\((\w+),\s*(\w+)\)", strip(read(folder_prep))):
                # Arma and Windows ignore the case of file names, Linux (CI) does not
                folder_path = os.path.join(addon, module)
                files = {file.lower() for file in os.listdir(folder_path)} if os.path.isdir(folder_path) else set()
                if ("fnc_" + name + ".sqf").lower() in files:
                    functions.add(name.lower())
    return functions


def find_radios():
    """{CfgWeapons class: addon path} of the classes with arsenal stats."""
    radios = {}
    for name in sorted(os.listdir(ADDONS)):
        path = os.path.join(ADDONS, name, "CfgWeapons.hpp")
        if not os.path.exists(path):
            continue
        weapons = parse(read(path)).classes.get("CfgWeapons")
        for class_name, config in (weapons.classes.items() if weapons else []):
            if any(key.startswith(STAT) for key in config.values):
                radios[class_name] = (os.path.join(ADDONS, name), config)
    return radios


class Checker:
    def __init__(self):
        self.errors = 0

    def error(self, radio, message):
        self.errors += 1
        print("ERROR: {}: {}".format(radio, message))

    def check(self):
        events = interface_events()
        models = voice_models()
        racks = set(parse(read(RACKS_CONFIG)).classes.get("CfgVehicles", ConfigClass("")).classes)
        antennas = set(parse(read(ANTENNAS_CONFIG)).classes.get("CfgAcreComponents", ConfigClass("")).classes)
        crate = set()
        for directory, _, files in os.walk(ADDONS):
            for name in files:
                if name.endswith(".hpp"):
                    crate.update(re.findall(r"MACRO_ADDITEM\((ACRE_\w+),", read(os.path.join(directory, name))))
        class_names = read(CLASS_NAMES_DOC) if os.path.exists(CLASS_NAMES_DOC) else ""
        radios = find_radios()
        print("Checking {} radios".format(len(radios)))
        for radio, (addon, weapon) in radios.items():
            self.check_components(radio, addon, events)
            self.check_weapon(radio, weapon, models, racks, antennas)
            if radio not in crate:
                self.error(radio, "is not in the radio supply crate (MACRO_ADDITEM in an ACRE_RadioSupplyCrate class)")
            if "`" + radio + "`" not in class_names:
                self.error(radio, "is not listed in docs/wiki/class-names.md")

    def check_components(self, radio, addon, events):
        path = os.path.join(addon, "CfgAcreRadios.hpp")
        if not os.path.exists(path):
            self.error(radio, "has no CfgAcreRadios.hpp in " + os.path.basename(addon))
            return
        components = parse(read(path)).classes.get("CfgAcreComponents")
        if components is None or radio not in components.classes:
            self.error(radio, "has no CfgAcreComponents class in " + os.path.relpath(path, ROOT))
            return
        interfaces = inherited(components, radio, "Interfaces")
        if interfaces is None:
            self.error(radio, "has no Interfaces class")
            return
        functions = prepped_functions(addon)
        prefix = "QFUNC("
        handled = set()
        for interface, config in interfaces.classes.items():
            for event, handler in config.values.items():
                handled.add((interface, event))
                if interface in events and event not in events[interface]:
                    self.error(radio, "{} {} is not an event of {}".format(interface, event, interface))
                if isinstance(handler, str) and handler.startswith(prefix):
                    function = handler[len(prefix):-1].lower()  # SQF names and Windows paths ignore case
                    if function not in functions:
                        self.error(radio, "{} {} = {}: no fnc_{}.sqf compiled by the addon's PREP".format(
                            interface, event, handler, function))
        for interface, interface_events_ in events.items():
            for event, required in interface_events_.items():
                if required and event not in OWN_EVENTS and (interface, event) not in handled:
                    self.error(radio, "does not handle the required event {} {}".format(interface, event))
        receivers = inherited(components, radio, "tre_receivers")
        if receivers is not None:
            try:
                count = int(float(receivers))
            except ValueError:
                count = None  # a macro: the addon's script_component.hpp defines it
                count = self.macro_number(addon, receivers)
            if count is None or count < 1:
                self.error(radio, "tre_receivers must be a number of at least 1, not " + str(receivers))
            elif count > 1:
                for event in RECEIVER_EVENTS:
                    if ("CfgAcreDataInterface", event) not in handled:
                        self.error(radio, "has {} receivers but does not handle CfgAcreDataInterface {}".format(count, event))

    def macro_number(self, addon, macro):
        header = os.path.join(addon, "script_component.hpp")
        if not os.path.exists(header):
            return None
        match = re.search(r"^#define\s+" + re.escape(macro) + r"\s+(-?\d+)\s*$", read(header), re.MULTILINE)
        return int(match.group(1)) if match else None

    def check_weapon(self, radio, weapon, models, racks, antennas):
        values = weapon.values
        model = values.get("tre_soundModel")
        if model is None:
            self.error(radio, "has no tre_soundModel (CfgWeapons): its voice would be the generic radio")
        else:
            try:
                number = int(model)
            except ValueError:
                number = -1
            if models.get(number) in (None,) + NOT_VOICE_MODELS:
                self.error(radio, "tre_soundModel {} is not a radio voice of RadioVoice.h (voices: {})".format(
                    model, ", ".join("{} {}".format(n, m) for n, m in sorted(models.items()) if m not in NOT_VOICE_MODELS)))
        if values.get("tre_gesture", "") not in GESTURES:
            self.error(radio, 'tre_gesture must be "" or "headset"')
        field = values.get("tre_channelNameField")
        if field is not None and field not in CHANNEL_NAME_FIELDS:
            self.error(radio, "tre_channelNameField must be one of " + ", ".join(CHANNEL_NAME_FIELDS))
        paths = values.get("tre_audioPaths", [])
        for key in ("tre_speakerAudioPath", "tre_headsetAudioPath"):
            if key in values and values[key] not in paths:
                self.error(radio, "{} {} is not in tre_audioPaths[]".format(key, values[key]))
        if ("tre_speakerAudioPath" in values) != ("tre_headsetAudioPath" in values):
            self.error(radio, "set both tre_speakerAudioPath and tre_headsetAudioPath, or neither")
        if "tre_fastChannelBlock" in values and "tre_fastChannelWrap" in values:
            self.error(radio, "set tre_fastChannelBlock or tre_fastChannelWrap, not both")
        for rack in values.get("tre_racks", []):
            if rack not in racks:
                self.error(radio, "tre_racks: {} is not a rack of sys_rack".format(rack))
        for antenna in values.get("tre_compatibleAntennas", []):
            if antenna not in antennas:
                self.error(radio, "tre_compatibleAntennas: {} is not an antenna of sys_antenna".format(antenna))
        if values.get("tre_sidePresets", "0") not in ("0", "1"):
            self.error(radio, "tre_sidePresets must be 0 or 1")


def main():
    checker = Checker()
    checker.check()
    if checker.errors:
        print("Radio check FAILED: {} error(s)".format(checker.errors))
        return 1
    print("Radio check PASSED")
    return 0


if __name__ == "__main__":
    sys.exit(main())
