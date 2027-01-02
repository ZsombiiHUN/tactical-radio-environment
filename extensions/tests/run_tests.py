#!/usr/bin/env python3
"""Runs the extension tests against a TRE_TEST_BUILD build.

  cmake -S extensions -B <build dir> -A x64 -DTRE_TEST_BUILD=ON
  cmake --build <build dir> --config RelWithDebInfo --target Arma2TS ACRE2TS ACRE2Steam ts_host tre_audio_lab tre_presence_test tre_message_test tre_propagation_test tre_jamming_test tre_terrain_math_test tre_terrain_load_test tre_map_cache_test tre_log_test acre
  python -I extensions/tests/run_tests.py <build dir>

Python must match the build: 64-bit for -A x64, 32-bit for -A Win32 (py -3-32).
The test DLLs use pipe names ending in _tretest, so this can run next to a real game and TeamSpeak.
"""
import glob
import os
import struct
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
SKIPPED = 77


def find(build_dir, name):
    matches = glob.glob(os.path.join(build_dir, "bin", "**", name), recursive=True)
    if not matches:
        sys.exit(f"{name} not found under {build_dir}\\bin - is this a TRE_TEST_BUILD build?")
    return max(matches, key=os.path.getmtime)


def dll_bits(path):
    with open(path, "rb") as f:
        f.seek(0x3C)
        f.seek(struct.unpack("<I", f.read(4))[0])
        signature, machine = struct.unpack("<4sH", f.read(6))
    bits = {0x014C: 32, 0x8664: 64}.get(machine)
    if signature != b"PE\0\0" or bits is None:
        sys.exit(f"{path} is not an x86 or x64 DLL")
    return bits


def main():
    if len(sys.argv) != 2:
        print(__doc__)
        return 2
    build_dir = os.path.abspath(sys.argv[1])
    arma_dll = find(build_dir, "Arma2TS.dll")
    bits, python_bits = dll_bits(arma_dll), struct.calcsize("P") * 8
    if bits != python_bits:
        sys.exit(f"This is a {bits}-bit build, but this Python is {python_bits}-bit and cannot load its DLLs. "
                 f"Run it with a {bits}-bit Python{' (py -3-32)' if bits == 32 else ''}.")
    plugin_dll = find(build_dir, "ACRE2TS.dll")
    host = find(build_dir, "ts_host.exe")
    audio_lab = find(build_dir, "tre_audio_lab.exe")
    steam_dll = find(build_dir, "ACRE2Steam.dll")
    presence_test = find(build_dir, "tre_presence_test.exe")
    message_test = find(build_dir, "tre_message_test.exe")
    propagation_test = find(build_dir, "tre_propagation_test.exe")
    jamming_test = find(build_dir, "tre_jamming_test.exe")
    log_test = find(build_dir, "tre_log_test.exe")
    terrain_math_test = find(build_dir, "tre_terrain_math_test.exe")
    terrain_load_test = find(build_dir, "tre_terrain_load_test.exe")
    map_cache_test = find(build_dir, "tre_map_cache_test.exe")
    signal_dll = find(build_dir, "acre.dll")

    results = {}
    print("== Audio processing checks")
    results["tre_audio_lab"] = subprocess.call([audio_lab, "test"])
    print()
    print("== Who has TRE (TeamSpeak info panel and channel check)")
    results["tre_presence_test"] = subprocess.call([presence_test])
    print()
    print("== Plugin commands from other TeamSpeak clients, malformed messages")
    results["tre_message_test"] = subprocess.call([message_test])
    print()
    print("== Radio propagation model")
    results["tre_propagation_test"] = subprocess.call([propagation_test])
    print()
    print("== Jamming")
    results["tre_jamming_test"] = subprocess.call([jamming_test])
    print()
    print("== Log of the Arma extensions")
    with tempfile.TemporaryDirectory(prefix="tre_tests_") as work_dir:
        results["tre_log_test"] = subprocess.call([log_test], cwd=work_dir)
    print()
    print("== Terrain and antenna maths")
    with tempfile.TemporaryDirectory(prefix="tre_tests_") as work_dir:
        results["tre_terrain_math_test"] = subprocess.call([terrain_math_test], cwd=work_dir)
    print()
    print("== Terrain and antennas from PBOs, terrain files")
    for name, test in (("tre_terrain_load_test", terrain_load_test), ("tre_map_cache_test", map_cache_test)):
        with tempfile.TemporaryDirectory(prefix="tre_tests_") as work_dir:
            results[name] = subprocess.call([test], cwd=work_dir)
    print()
    print("== Radio arsenal ranges against the propagation model")
    results["radio_stats_checker"] = subprocess.call([sys.executable, "-I", os.path.join(ROOT, "tools", "radio_stats_checker.py"),
                                                      "--propagation-test", propagation_test])
    print()
    results["test_signal_dll"] = subprocess.call([sys.executable, "-I", os.path.join(HERE, "test_signal_dll.py"), signal_dll])
    print()
    results["test_steam_dll"] = subprocess.call([sys.executable, "-I", os.path.join(HERE, "test_steam_dll.py"), steam_dll])
    print()
    print("== Arma extension against a fake TeamSpeak plugin")
    results["test_arma_dll"] = subprocess.call([sys.executable, "-I", os.path.join(HERE, "test_arma_dll.py"), arma_dll])
    print()
    print("== TeamSpeak reconnects and server tabs")
    results["test_connect"] = subprocess.call([sys.executable, "-I", os.path.join(HERE, "test_connect.py"), build_dir,
                                               "server_reconnect", "second_tab_connects", "second_tab_disconnects",
                                               "failed_tab", "own_tab_closes", "select_before_game", "select_during_game",
                                               "select_after_drop", "baseline", "no_server", "plugin_off",
                                               "plugin_toggled", "teamspeak_restart", "game_restart"])
    # Not -I: imports test_duplex.py from its own folder
    results["test_session"] = subprocess.call([sys.executable, "-B", os.path.join(HERE, "test_session.py"), build_dir])
    print()
    print("== Mutes for the game: always lifted again, the player's own mutes stay")
    # Not -I: imports test_duplex.py from its own folder
    results["test_mutes"] = subprocess.call([sys.executable, "-B", os.path.join(HERE, "test_mutes.py"), build_dir])
    print()
    print("== Switching to the mission's TeamSpeak channel")
    # Not -I: imports test_duplex.py and test_session.py from its own folder
    results["test_channel_move"] = subprocess.call([sys.executable, "-B", os.path.join(HERE, "test_channel_move.py"), build_dir])
    with tempfile.TemporaryDirectory(prefix="tre_tests_") as config_dir:
        print("\n== Arma extension against the TeamSpeak plugin")
        results["test_e2e"] = subprocess.call([sys.executable, "-I", os.path.join(HERE, "test_e2e.py"),
                                               arma_dll, plugin_dll, host, config_dir])
    with tempfile.TemporaryDirectory(prefix="tre_tests_") as config_dir:
        print("\n== Radio background end to end (fake TeamSpeak channel)")
        results["test_background_e2e"] = subprocess.call([sys.executable, "-I", os.path.join(HERE, "test_background_e2e.py"),
                                                          arma_dll, plugin_dll, host, config_dir])
    print()
    print("== One player's transmission reaches another player's game")
    # Not -I: imports test_duplex.py from its own folder
    results["test_speaking_route"] = subprocess.call([sys.executable, "-B", os.path.join(HERE, "test_speaking_route.py"), build_dir])
    print()
    print("== Talkers who mute, reconnect or leave")
    # Not -I: imports test_duplex.py from its own folder
    results["test_speaker_updates"] = subprocess.call([sys.executable, "-B", os.path.join(HERE, "test_speaker_updates.py"), build_dir])
    print()
    print("== Talkers whose start of speaking got lost")
    # Not -I: imports test_duplex.py from its own folder
    results["test_lost_start"] = subprocess.call([sys.executable, "-B", os.path.join(HERE, "test_lost_start.py"), build_dir])
    print()
    print("== Several talk keys at once, changes of the speaker layout")
    # Not -I: imports test_duplex.py and test_session.py from its own folder
    results["test_talk_keys"] = subprocess.call([sys.executable, "-B", os.path.join(HERE, "test_talk_keys.py"), build_dir])
    print()
    results["test_ptt_beep"] = subprocess.call([sys.executable, "-I", "-B", os.path.join(HERE, "test_ptt_beep.py"), build_dir])
    # Exit code of a test that passed but could not run all its checks on this machine
    texts = {0: "passed", SKIPPED: "passed, but some checks were SKIPPED (see above)"}
    for name, code in results.items():
        print(f"{name}: {texts.get(code, 'FAILED')}")
    return 0 if all(code in texts for code in results.values()) else 1


if __name__ == "__main__":
    sys.exit(main())
