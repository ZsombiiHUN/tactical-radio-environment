"""In-game regression test of TRE: a dedicated server and one windowed client on tre_regression.VR.

The plugin runs in ts_host.exe, a stand-in for TeamSpeak (extensions/tests), so no TeamSpeak is needed. Its DLLs and the
mod's must come from a test build (cmake -DACRE_TEST_PIPES=ON, see extensions/tests/run_tests.py): those use their own
pipes and do not touch a real TeamSpeak. Prints every check, script errors of both logs and a summary.

Usage: python run_regression.py <mod folder> <plugin DLL> <ts_host.exe> [--server <dir>] [--game <dir>]
                                [--mods <CBA folder> <ACE folder>] [--logs <dir>] [--part all|checks|loadouts]
--part loadouts only runs the stress test with saved loadouts, --part checks everything else.
Exit code 0 if every check passed and TRE raised no script error.
"""
import argparse
import glob
import os
import re
import shutil
import subprocess
import sys
import tempfile
import time

HERE = os.path.dirname(os.path.abspath(__file__))
STEAM = r"C:\Program Files (x86)\Steam\steamapps\common"
MISSION = "tre_regression.VR"
PORT = 2472
SERVER_TIMEOUT_S = 100
CONNECT_TIMEOUT_S = 100
CLIENT_TIMEOUT_S = 9 * 60


def read(path):
    if not path:
        return ""
    with open(path, encoding="utf-8", errors="replace") as file:
        return file.read()


def newest(pattern, start):
    files = [f for f in glob.glob(pattern) if os.path.getmtime(f) > start]
    return max(files, key=os.path.getmtime) if files else None


def wait_for(text, pattern, start, processes, timeout):
    deadline = time.time() + timeout
    while time.time() < deadline:
        if any(p.poll() is not None for p in processes):
            print("A process ended early")
            return False
        if text in read(newest(pattern, start)):
            return True
        time.sleep(1)
    print(f"Timed out waiting for '{text}'")
    return False


def script_errors(log):
    """Different script errors, each with the lines that say where it happened."""
    lines = log.splitlines()
    errors = {}
    for i, line in enumerate(lines):
        if re.search(r"Error in expression", line):
            where = [entry[9:].strip() for entry in lines[i:i + 12] if re.search(r"Error position|  Error |^[ \d:]+File ", entry)]
            text = " | ".join(where[:3])[:500]
            errors[text] = errors.get(text, 0) + 1
    return errors


def starting_level(host_log, client_log):
    """#168: the first transmission of the mission carries the starting voice level, not the plugin's own default"""
    expected = re.search(r"TRETEST INFO starting voice level ([\d.e+-]+)", client_log)
    # relay ext_remoteStartSpeaking:<client>,<language>,<net ID>,<type>,<radio>,<voice level>,...
    sent = re.search(r"^relay ext_remoteStartSpeaking:(?:[^,\n]*,){5}([\d.]+)", host_log, re.M)
    good = bool(expected and sent) and abs(float(expected[1]) - float(sent[1])) < 0.001
    return (f"{'PASS' if good else 'FAIL'} #168 the first transmission has the starting voice level: "
            f"got {sent and sent[1]}, expected {expected and expected[1]}")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("mod")
    parser.add_argument("plugin")
    parser.add_argument("ts_host")
    parser.add_argument("--server", default=os.path.join(STEAM, "Arma 3 Server"))
    parser.add_argument("--game", default=os.path.join(STEAM, "Arma 3"))
    parser.add_argument("--mods", nargs="*")
    parser.add_argument("--logs")
    parser.add_argument("--part", choices=("all", "checks", "loadouts"), default="all")
    args = parser.parse_args()
    workshop = os.path.join(args.game, "!Workshop")
    mods = args.mods or [os.path.join(workshop, "@CBA_A3"), os.path.join(workshop, "@ace")]
    mod_arg = "-mod=" + ";".join([*mods, os.path.abspath(args.mod)])

    start = time.time()
    work = tempfile.mkdtemp(prefix="tre_regression_")
    mission = os.path.join(args.server, "mpmissions", MISSION)
    shutil.copytree(os.path.join(HERE, MISSION), mission, dirs_exist_ok=True)
    with open(os.path.join(mission, "cba_settings.sqf"), "w", encoding="ascii") as file:
        file.write("\n")
    with open(os.path.join(mission, "part.sqf"), "w", encoding="ascii") as file:
        file.write(f'"{args.part}"\n')
    config = os.path.join(work, "server.cfg")
    with open(config, "w", encoding="ascii") as file:
        file.write('hostname="tre-regression"; persistent=1; maxPlayers=2; BattlEye=0; verifySignatures=0; loopback=1;\n'
                   f'class Missions {{ class T {{ template="{MISSION}"; difficulty="Regular"; }}; }};\n')
    host_dir = os.path.join(work, "host")
    os.makedirs(host_dir)
    server_logs = os.path.join(work, "*.rpt")
    client_logs = os.path.join(os.environ["LOCALAPPDATA"], "Arma 3", "arma3_x64_*.rpt")

    host_log = os.path.join(work, "host.txt")
    host = server = client = None
    done = False
    try:
        with open(host_log, "w", encoding="utf-8") as output:  # --duplex: with the plugin's messages to other players
            host = subprocess.Popen([args.ts_host, os.path.abspath(args.plugin), str(SERVER_TIMEOUT_S + 2 * CONNECT_TIMEOUT_S + CLIENT_TIMEOUT_S), host_dir, "--channel", "4", "10", "-", "--duplex"],
                                    stdin=subprocess.PIPE, stdout=output, stderr=subprocess.DEVNULL, text=True)
        server = subprocess.Popen([os.path.join(args.server, "arma3server_x64.exe"), f"-config={config}", f"-profiles={work}",
                                   f"-port={PORT}", "-autoInit", "-noSound", mod_arg], cwd=args.server)
        if wait_for("TRETEST server done", server_logs, start, [server, host], SERVER_TIMEOUT_S):
            for _ in range(2):  # Arma sometimes hangs before it connects, then a second start helps
                if client:
                    client.kill()
                    client.wait()
                client = subprocess.Popen([os.path.join(args.game, "arma3_x64.exe"), "-connect=127.0.0.1", f"-port={PORT}", "-skipIntro",
                                           "-noSplash", "-name=TRETEST", "-window", "-noPause", "-noPauseAudio", "-world=empty", mod_arg],
                                          cwd=args.game)
                if wait_for("Starting mission:", client_logs, start, [server, host, client], CONNECT_TIMEOUT_S):
                    break
            done = wait_for("TRETEST client done", client_logs, start, [server, host, client], CLIENT_TIMEOUT_S)
    finally:
        for process in (client, server, host):
            if process and process.poll() is None:
                process.kill()
                process.wait()
        shutil.rmtree(mission, ignore_errors=True)

    failed = 0 if done else 1
    passed = 0
    for name, path in (("server", newest(server_logs, start)), ("client", newest(client_logs, start) if client else None)):
        log = read(path)
        print(f"== {name}")
        for line in re.findall(r"TRETEST (.*)", log):
            print(f"  {line[:400]}")
            passed += line.startswith("PASS")
            failed += line.startswith("FAIL")
        for error, count in script_errors(log).items():
            print(f"  SCRIPT ERROR x{count} {error}")
            failed += MISSION not in error and "__CUR_MP" not in error  # the test's own are only shown
        if path and args.logs:
            os.makedirs(args.logs, exist_ok=True)
            shutil.copy(path, os.path.join(args.logs, f"{name}.rpt"))
    if args.part != "checks":  # the other checks change the level before they transmit
        result = starting_level(read(host_log), read(newest(client_logs, start)) if client else "")
        print(f"== plugin\n  {result}")
        passed += result.startswith("PASS")
        failed += result.startswith("FAIL")
    if args.logs and os.path.exists(host_log):
        shutil.copy(host_log, args.logs)
    shutil.rmtree(work, ignore_errors=True)
    print(f"{passed} passed, {failed} failed, {time.time() - start:.0f} s")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
