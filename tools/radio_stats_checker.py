#!/usr/bin/env python3
"""Checks the radios' arsenal stats (tre_arsenalStats_* in CfgWeapons) for unit mistakes and stale values.

  python3 tools/radio_stats_checker.py
      Checks every radio's stats: frequencies in Hz inside a sane band, powers in mW, ranges, voice and modes, and
      that the propagation test's radio table (extensions/tests/tre_propagation_test.cpp) matches the configs.

  python3 tools/radio_stats_checker.py --propagation-test <tre_propagation_test executable> [--fix]
      Also runs the propagation model and checks that every radio's tre_arsenalStats_range[] is what the model gives
      (within one rounding step, so compilers may differ in the last digit). With --fix, writes the model's values.

Exit code: number of errors (0 = all good).
"""
import argparse
import math
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ADDONS = os.path.join(ROOT, "addons")
PROPAGATION_TEST_SOURCE = os.path.join(ROOT, "extensions", "tests", "tre_propagation_test.cpp")
RADIO_MODES_CONFIG = os.path.join(ADDONS, "sys_modes", "CfgAcreRadioModes.hpp")

STAT_PREFIX = r"EGVAR\(arsenalStats,(\w+)\)"
STAT_RE = re.compile(STAT_PREFIX + r"(\[\])?\s*=\s*(.+?);")
CLASS_RE = re.compile(r"^\s*class\s+(\w+)\s*(?::\s*\w+)?\s*\{", re.MULTILINE)

FREQUENCY_LOWEST = 1e6    # Hz: anything lower is a kHz/MHz mix-up
FREQUENCY_HIGHEST = 10e9  # Hz
POWER_LOWEST = 1.0        # mW
POWER_HIGHEST = 1e6       # mW (1 kW): anything higher is a W/mW mix-up
RANGE_HIGHEST = 200e3     # m
VOICE_VALUES = (0, 1, 2)  # analog only, analog + digital (encrypted channels), digital only

REQUIRED = ("frequencyMin", "frequencyMax", "transmitPower", "range", "voice", "modes")


def round_range(metres):
    """Rounding of the arsenal ranges: 10 m under 1 km, else 100 m."""
    step = range_step(metres)
    return int(math.floor(metres / step + 0.5) * step)


def range_step(metres):
    return 10 if metres < 1000 else 100


def parse_value(text):
    text = text.strip()
    if text.startswith("{"):
        inner = text.strip("{}").strip()
        if not inner:
            return []
        return [parse_value(part) for part in inner.split(",")]
    if text.startswith('"'):
        return text.strip('"')
    try:
        return float(text)
    except ValueError:
        return text  # a macro or expression: reported by the checks that need a number


def own_entries(body):
    """A class body with its nested classes blanked out (same length, so offsets stay valid)."""
    result = list(body)
    for match in CLASS_RE.finditer(body):
        start = match.end() - 1
        if result[start] != "{":
            continue  # inside a nested class already blanked
        depth = 0
        for index in range(start, len(body)):
            if body[index] == "{":
                depth += 1
            elif body[index] == "}":
                depth -= 1
                if depth == 0:
                    for position in range(match.start(), index + 1):
                        if result[position] != "\n":
                            result[position] = " "
                    break
    return "".join(result)


def class_blocks(source):
    """Yields (class name, body, body start offset) of every class with arsenal stats in its own body."""
    for match in CLASS_RE.finditer(source):
        depth = 0
        start = match.end() - 1
        for index in range(start, len(source)):
            if source[index] == "{":
                depth += 1
            elif source[index] == "}":
                depth -= 1
                if depth == 0:
                    own = own_entries(source[start + 1:index])
                    if re.search(STAT_PREFIX, own):
                        yield match.group(1), own, start + 1
                    break


def find_radios():
    radios = {}
    for directory, _, files in os.walk(ADDONS):
        for name in files:
            if name != "CfgWeapons.hpp":
                continue
            path = os.path.join(directory, name)
            # newline="" keeps CRLF, so the offsets match the file --fix writes
            with open(path, encoding="utf-8", newline="") as file:
                source = file.read()
            for class_name, body, offset in class_blocks(source):
                stats = {}
                for stat in STAT_RE.finditer(body):
                    stats[stat.group(1)] = {
                        "value": parse_value(stat.group(3)),
                        "array": stat.group(2) is not None,
                        "span": (offset + stat.start(3), offset + stat.end(3)),
                    }
                radios[class_name] = {"path": path, "stats": stats}
    return radios


def radio_modes():
    with open(RADIO_MODES_CONFIG, encoding="utf-8") as file:
        source = file.read()
    return set(re.findall(r"^\s{4}class\s+(\w+)\s*\{", source, re.MULTILINE))


def propagation_table():
    """The radios of the propagation test's range table: class, frequency (MHz), power (mW)."""
    with open(PROPAGATION_TEST_SOURCE, encoding="utf-8") as file:
        source = file.read()
    table = re.search(r"const Radio kRadios\[\] = \{(.*?)\n\};", source, re.DOTALL)
    if not table:
        return None
    rows = re.findall(r'\{\s*"[^"]*",\s*"(\w+)",\s*([\d.]+),\s*([\d.]+),', table.group(1))
    return {name: (float(frequency), float(power)) for name, frequency, power in rows}


class Checker:
    def __init__(self):
        self.errors = 0

    def error(self, radio, message):
        self.errors += 1
        print(f"  ERROR: {radio}: {message}")

    def number(self, radio, stats, name):
        """The stat's value if it is a plain number, else None (missing ones are reported by check_radio)."""
        if name not in stats:
            return None
        value = stats[name]["value"]
        if not isinstance(value, float) or stats[name]["array"]:
            self.error(radio, f"tre_arsenalStats_{name} must be a plain number, is {value!r}")
            return None
        return value

    def check_radio(self, radio, data, modes):
        stats = data["stats"]
        for name in REQUIRED:
            if name not in stats:
                self.error(radio, f"missing tre_arsenalStats_{name}")

        low = self.number(radio, stats, "frequencyMin")
        high = self.number(radio, stats, "frequencyMax")
        for name, value in (("frequencyMin", low), ("frequencyMax", high)):
            if value is not None and not FREQUENCY_LOWEST <= value <= FREQUENCY_HIGHEST:
                self.error(radio, f"tre_arsenalStats_{name} = {value:g} is not a radio frequency in Hz "
                                  f"({FREQUENCY_LOWEST:g} to {FREQUENCY_HIGHEST:g}): write MHz as e6, GHz as e9")
        if low is not None and high is not None and low >= high:
            self.error(radio, f"frequencyMin ({low:g}) must be below frequencyMax ({high:g})")

        power = self.number(radio, stats, "transmitPower")
        power_min = self.number(radio, stats, "transmitPowerMin")
        rack = self.number(radio, stats, "rackPower")
        for name, value in (("transmitPower", power), ("transmitPowerMin", power_min), ("rackPower", rack)):
            if value is not None and not POWER_LOWEST <= value <= POWER_HIGHEST:
                self.error(radio, f"tre_arsenalStats_{name} = {value:g} is not a power in mW "
                                  f"({POWER_LOWEST:g} to {POWER_HIGHEST:g}): 5 W is 5000")
        if power is not None and power_min is not None and power_min >= power:
            self.error(radio, f"transmitPowerMin ({power_min:g}) must be below transmitPower ({power:g}), or left out")
        if power is not None and rack is not None and rack < power:
            self.error(radio, f"rackPower ({rack:g}) is below transmitPower ({power:g})")

        if "range" in stats:
            values = stats["range"]["value"]
            if not stats["range"]["array"] or not isinstance(values, list) or len(values) != 4 \
                    or not all(isinstance(v, float) for v in values):
                self.error(radio, "tre_arsenalStats_range[] must be {open clear, open max, town clear, town max} in m")
            else:
                if not all(0 < v <= RANGE_HIGHEST for v in values):
                    self.error(radio, f"tre_arsenalStats_range[] values must be metres (1 to {RANGE_HIGHEST:g})")
                if values[0] > values[1] or values[2] > values[3]:
                    self.error(radio, "tre_arsenalStats_range[]: a clear range is longer than its maximum")
        if "effectiveRange" in stats and "range" in stats:
            self.error(radio, "has both tre_arsenalStats_range[] and the old effectiveRange text: remove the text")

        voice = self.number(radio, stats, "voice")
        if voice is not None and voice not in VOICE_VALUES:
            self.error(radio, f"tre_arsenalStats_voice = {voice:g}, must be 0 (analog), 1 (analog + digital) or 2 (digital)")

        if "modes" in stats:
            values = stats["modes"]["value"]
            if not stats["modes"]["array"] or not isinstance(values, list) or not values \
                    or not all(isinstance(v, str) for v in values):
                self.error(radio, "tre_arsenalStats_modes[] must be a list of CfgAcreRadioModes class names")
            else:
                for mode in values:
                    if mode not in modes:
                        self.error(radio, f"tre_arsenalStats_modes[]: no radio mode '{mode}' in CfgAcreRadioModes")

        speaker = self.number(radio, stats, "externalSpeaker")
        if speaker is not None and speaker not in (0, 1):
            self.error(radio, f"tre_arsenalStats_externalSpeaker = {speaker:g}, must be 0 or 1")

    def check_propagation_table(self, radios):
        table = propagation_table()
        if table is None:
            self.error("tre_propagation_test.cpp", "kRadios table not found")
            return
        for radio, (frequency, power) in table.items():
            if radio not in radios:
                self.error("tre_propagation_test.cpp", f"radio {radio} has no arsenal stats in any CfgWeapons.hpp")
                continue
            stats = radios[radio]["stats"]
            low = stats.get("frequencyMin", {}).get("value")
            high = stats.get("frequencyMax", {}).get("value")
            if isinstance(low, float) and isinstance(high, float) and not low <= frequency * 1e6 <= high:
                self.error(radio, f"the propagation test uses {frequency:g} MHz, outside the radio's band")
            top = stats.get("transmitPower", {}).get("value")
            bottom = stats.get("transmitPowerMin", {}).get("value", top)
            if isinstance(top, float) and isinstance(bottom, float) and not bottom <= power <= top:
                self.error(radio, f"the propagation test uses {power:g} mW, outside the radio's transmit power")
        for radio in radios:
            if radio not in table:
                self.error(radio, "is not in the propagation test's radio table (kRadios), so its ranges are unchecked")

    def check_ranges(self, radios, executable, fix):
        try:
            output = subprocess.run([executable, "arsenal"], capture_output=True, text=True, timeout=600).stdout
        except (OSError, subprocess.TimeoutExpired) as exception:
            self.error("tre_propagation_test", f"could not run {executable}: {exception}")
            return
        model = {}
        for line in output.splitlines():
            parts = line.split()
            if len(parts) == 6 and parts[0] == "arsenal":
                model[parts[1]] = [float(value) for value in parts[2:]]
        if not model:
            self.error("tre_propagation_test", "printed no 'arsenal' lines")
            return

        edits = {}
        for radio, values in sorted(model.items()):
            if radio not in radios or "range" not in radios[radio]["stats"]:
                continue
            stat = radios[radio]["stats"]["range"]
            expected = [round_range(value) for value in values]
            current = stat["value"]
            stale = not isinstance(current, list) or len(current) != 4 or any(
                not isinstance(c, float) or abs(c - e) > range_step(e) for c, e in zip(current, expected))
            if stale:
                wanted = "{" + ", ".join(str(value) for value in expected) + "}"
                if fix:
                    edits.setdefault(radios[radio]["path"], []).append((stat["span"], wanted))
                    print(f"  fixed: {radio}: tre_arsenalStats_range[] = {wanted}")
                else:
                    self.error(radio, f"tre_arsenalStats_range[] is out of date, the model gives {wanted} "
                                      "(run tools/radio_stats_checker.py --propagation-test <exe> --fix)")

        for path, changes in edits.items():
            with open(path, encoding="utf-8", newline="") as file:
                source = file.read()
            for (start, end), text in sorted(changes, reverse=True):
                source = source[:start] + text + source[end:]
            with open(path, "w", encoding="utf-8", newline="") as file:
                file.write(source)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--propagation-test", help="tre_propagation_test executable, to check the ranges")
    parser.add_argument("--fix", action="store_true", help="write the model's ranges into the configs")
    args = parser.parse_args()
    if args.fix and not args.propagation_test:
        parser.error("--fix needs --propagation-test")

    radios = find_radios()
    modes = radio_modes()
    checker = Checker()
    print(f"Checking arsenal stats of {len(radios)} radios")
    for radio, data in sorted(radios.items()):
        checker.check_radio(radio, data, modes)
    checker.check_propagation_table(radios)
    if args.propagation_test:
        checker.check_ranges(radios, args.propagation_test, args.fix)

    print("Radio stats PASSED" if checker.errors == 0 else f"Radio stats FAILED: {checker.errors} errors")
    return checker.errors


if __name__ == "__main__":
    sys.exit(main())
