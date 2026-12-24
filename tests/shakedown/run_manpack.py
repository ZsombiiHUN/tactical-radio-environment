"""Two players in the real game, each with their own Manpack: a dedicated Arma server, two Arma clients, a Manpack server
and two Manpack clients without a window, all on this PC. A recorded voice goes into one player's microphone, and what
the other player's headphones would play is recorded and compared with it.

Needs Shakedown (github.com/casvanluijtelaar/shakedown), a shakedown.local.toml next to this file with the folders of the
game, CBA, ACE and of the mod under test, which must be <game>/@tre_manpack_test (this script makes and removes that link),
and what extensions/tests/test_manpack.py needs. Steam must be running, and no other game.

Usage: python -B run_manpack.py SHAKEDOWN_EXE MOD_FOLDER BUILD_A BUILD_B MANPACK_RELEASE_FOLDER [--setup mp|mp-ace] [--logs DIR]
MOD_FOLDER is a HEMTT build; its tre_arma_x64.dll is replaced by the one of BUILD_A in a copy, and its tre_steam DLLs, which
would install the plugin into the real TeamSpeak and Manpack, are left out.
"""
import argparse
from contextlib import ExitStack
import json
import os
from pathlib import Path
import shutil
import socket
import subprocess
import sys
import tempfile
import time
import tomllib

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[1]/"extensions"/"tests"))
from test_duplex import correlation, db, envelope, read_wav, syllables, wav  # noqa: E402
import test_manpack  # noqa: E402
from test_manpack import check, failures  # noqa: E402

LINK = "@tre_manpack_test"


class Voice(test_manpack.Player):
    """A Manpack client with TRE's plugin. Unlike in test_manpack.py its game is a real one."""
    def __init__(self, name, build, manpack, server, root, stack):
        self.work = root/name
        (self.work/"local"/"Arma 3").mkdir(parents=True)
        self.plugin, = map(str, (build/"bin").rglob("ACRE2Manpack.dll"))
        self.lines = []
        self.proc = subprocess.Popen([str(manpack/"manpack-headless.exe"), server, str(self.work), self.plugin],
                                     env=dict(os.environ, LOCALAPPDATA=str(self.work/"local")), stdin=subprocess.PIPE,
                                     stdout=subprocess.PIPE, stderr=subprocess.STDOUT, encoding="utf-8")
        self.reader = test_manpack.threading.Thread(target=self.read, daemon=True)
        self.reader.start()
        stack.callback(self.close)

    def end_game(self):
        pass


class Game:
    def __init__(self, exe):
        self.exe = str(exe)

    def shakedown(self, *args, timeout=60):
        done = subprocess.run([self.exe, *args, "--project", str(HERE), "--json"], capture_output=True, text=True,
                              encoding="utf-8", timeout=timeout)
        try:
            return done.returncode, json.loads(done.stdout)
        except json.JSONDecodeError:
            return done.returncode, {"message": (done.stdout+done.stderr)[-3000:]}

    def run(self, machine, code, *args, ceiling=10):
        """The value of the code on that machine. It runs unscheduled if it starts with !, like the mod's own code."""
        if code.startswith("!"):
            code = "private _r = 0; isNil {_r = _this call {"+code[1:]+"}}; _r"
        exit_code, answer = self.shakedown("exec", "--machine", machine, "--code", code, "--args", json.dumps(args),
                                           "--ceiling", str(ceiling), timeout=ceiling+30)
        result = answer.get("results", {}).get(machine, {})
        assert exit_code == 0 and result.get("state") == "done", (machine, code, answer)
        return result.get("value")

    def wait(self, machine, condition, ceiling=10):
        _, answer = self.shakedown("wait", "--machine", machine, "--condition", condition, "--ceiling", str(ceiling),
                                   timeout=ceiling+30)
        return answer.get("met", False)


def hear(game, talker, listener, voices, mic, out, name, start, stop):
    """What the listener hears while the talker says mic between start() and stop()."""
    source, target = voices[talker], voices[listener]
    wav(source.work/"mic.wav", mic)
    path = out/(name.replace(":", "")+".wav")
    target.run("record")
    start()
    time.sleep(.2)
    during = game.run(listener, "tre_sys_core_speakers apply {name _x}")
    source.run(f"say {source.work/'mic.wav'}")
    stop()
    time.sleep(1.5)
    target.run(f"stop {path}")
    return read_wav(path), during


def compare(mic, heard):
    """Likeness of the voice in the worse ear, its level, and the level of the last 200 ms. Commands to the game take a
    while, so the voice may start anywhere in the recording."""
    ref = envelope(mic)
    ears = [envelope(heard[ear::2]) for ear in range(2)]
    score = min(max(correlation(ref, levels[lag:]+[0]*(len(ref)+13)) for lag in range(0, len(levels)-len(ref)//2, 2)) for levels in ears)
    return score, db(min(map(max, ears))), loudest(heard[-19200:])


def loudest(samples):
    return db(max(map(abs, samples)))


def give_radio(game, machine):
    """The IDs of its PRC-152 and of the PRC-343 that every soldier starts with."""
    game.run(machine, "removeBackpack player; player addBackpack 'B_Carryall_mcamo'; player addItemToBackpack 'ACRE_PRC152'; 1")
    assert game.wait(machine, "(([] call tre_api_fnc_getCurrentRadioList) findIf {'acre_prc152_id_' in toLower _x}) >= 0", 30)
    return game.run(machine, "!private _list = [] call tre_api_fnc_getCurrentRadioList; "
                    "private _of = {private _type = _this; _list select (_list findIf {(_type + '_id_') in toLower _x})}; "
                    "['acre_prc152' call _of, 'acre_prc343' call _of]")


def place(game, machine, east):
    game.run(machine, "player setPosASL [4000 + (_this select 0), 4000, (getPosASL player) select 2]; player setDir (_this select 1); 1",
             east, 90 if east == 0 else 270)
    time.sleep(1)


def play(game, voices, mic, out, server_restart):
    radio = {
        machine: (lambda m=machine: game.run(m, "![-1] call tre_sys_core_fnc_handleMultiPttKeyPress"),
                  lambda m=machine: game.run(m, "![-1] call tre_sys_core_fnc_handleMultiPttKeyPressUp")) for machine in voices}
    key = {machine: (lambda v=voice: v.run("key 1"), lambda v=voice: v.run("key 0")) for machine, voice in voices.items()}

    def heard(name, talker, listener, ways, least=-50):
        samples, during = hear(game, talker, listener, voices, mic, out, name, *ways[talker])
        score, level, tail = compare(mic, samples)
        check(f"{name}: heard, then silence", score > .6 and level > least and tail < -50,
              f"likeness {score:.2f}, {level:.0f} dBFS, afterwards {tail:.0f} dBFS, talking for the game: {during}")
        return level

    def silent(name, talker, listener, ways):
        samples, _ = hear(game, talker, listener, voices, mic, out, name, *ways[talker])
        check(f"{name}: not heard", loudest(samples) < -60, f"{loudest(samples):.0f} dBFS")

    for machine, voice in voices.items():
        ready = game.wait(machine, "missionNamespace getVariable ['ACRE_CORE_INIT', false]", 90)
        check(f"{machine}: TRE starts with Manpack", ready)
        state = voice.state()
        check(f"{machine}: the game has its player's own Manpack", game.run(machine, "tre_sys_core_ts3id") == state["id"], str(state))
        check(f"{machine}: Manpack knows about the game", state["in_game"] == 1)
        check(f"{machine}: moved to the mission's channel", voice.wait(lambda: voice.state()["channel"] == 2, 10))
        game.run(machine, "![] call tre_sys_core_fnc_updateVOIPInfo")
        check(f"{machine}: the game knows the channel", game.wait(machine, "(call tre_api_fnc_getVOIPChannelName) == 'ACRE shakedown'"))
        check(f"{machine}: no version warning", game.run(machine, "ACRE_HAS_WARNED") is False,
              str(game.run(machine, "tre_sys_core_pluginVersion")))

    place(game, "p1", 0)
    place(game, "p2", 2)
    near = heard("direct speech at 2 m", "p1", "p2", key)
    heard("direct speech the other way", "p2", "p1", key)
    place(game, "p2", 25)
    far = heard("direct speech at 25 m", "p1", "p2", key, -80)
    check("direct speech gets quieter with distance", far < near-6, f"{near:.0f} dBFS at 2 m, {far:.0f} dBFS at 25 m")
    place(game, "p2", 900)
    silent("direct speech at 900 m", "p1", "p2", key)

    ids = {machine: give_radio(game, machine) for machine in voices}
    check("every radio has an ID of its own", len(set(sum(ids.values(), []))) == 4, str(ids))

    def take(kind):
        for machine in voices:
            game.run(machine, "![_this select 0] call tre_api_fnc_setCurrentRadio", ids[machine][kind])
    take(1)
    silent("squad radio (PRC-343) at 900 m", "p1", "p2", radio)
    place(game, "p2", 100)
    heard("squad radio (PRC-343) at 100 m", "p1", "p2", radio)
    place(game, "p2", 900)
    take(0)
    heard("radio at 900 m", "p1", "p2", radio)
    heard("radio the other way", "p2", "p1", radio)
    check("both radios are free again", all([game.wait(m, "ACRE_BROADCASTING_RADIOID == ''", 5) for m in voices]))
    check("microphones closed afterwards", not any(v.state()["sending"] for v in voices.values()))
    game.run("p2", "!([_this select 0, 3] call tre_api_fnc_setRadioChannel)", ids["p2"][0])
    silent("radio on another channel", "p1", "p2", radio)
    game.run("p2", "!([_this select 0, 1] call tre_api_fnc_setRadioChannel)", ids["p2"][0])
    heard("radio back on the channel", "p1", "p2", radio)

    game.run("p1", "player setUnconscious true; 1")
    check("unconscious: the game closes the microphone",
          game.wait("p1", "[player] call tre_sys_core_fnc_isMuted") and not voices["p1"].state()["sending"])
    time.sleep(1)
    place(game, "p2", 2)
    silent("unconscious: direct speech", "p1", "p2", key)
    silent("unconscious: radio", "p1", "p2", radio)
    game.run("p1", "player setUnconscious false; 1")
    game.wait("p1", "!([player] call tre_sys_core_fnc_isMuted)")
    time.sleep(1)
    heard("awake again: direct speech", "p1", "p2", key)

    place(game, "p2", 900)
    marks = {machine: len(voice.lines) for machine, voice in voices.items()}
    radio["p2"][0]()
    game.wait("p2", "ACRE_BROADCASTING_RADIOID != ''")
    server_restart()
    back = all(v.wait(lambda v=v, m=m: v.logged("TRE is ready", marks[m]), 40) for m, v in voices.items())
    again = all([v.wait(lambda v=v: v.state()["in_game"] == 1, 40) for v in voices.values()])
    check("the voice server restarts in the middle of the game: both are back", back and again)
    known = all([game.wait(m, f"tre_sys_core_ts3id == {v.state()['id']}", 15) for m, v in voices.items()])
    check("and the games know their new IDs", known)
    for voice in voices.values():
        voice.wait(lambda v=voice: v.state()["channel"] == 2, 15)
    time.sleep(3)
    radio["p2"][1]()
    time.sleep(1)
    heard("radio after a restart that cut the listener's own transmission", "p1", "p2", radio)
    heard("radio after the restart the other way", "p2", "p1", radio)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    for name in ("shakedown", "mod", "build_a", "build_b", "manpack"):
        parser.add_argument(name, type=Path)
    parser.add_argument("--setup", default="mp")
    parser.add_argument("--logs", type=Path)
    args = parser.parse_args()
    build_a, build_b, manpack = (p.resolve() for p in (args.build_a, args.build_b, args.manpack))
    local = tomllib.loads((HERE/"shakedown.local.toml").read_text(encoding="utf-8"))
    link = Path(local["game"])/LINK
    game = Game(args.shakedown.resolve())
    started = time.monotonic()
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as free:
        free.bind(("127.0.0.1", 0))
        address = f"127.0.0.1:{free.getsockname()[1]}"
    with tempfile.TemporaryDirectory(prefix="tre_two_", ignore_cleanup_errors=True) as tmp, ExitStack() as stack:
        root = Path(tmp)
        out = (args.logs or root/"out").resolve()
        out.mkdir(parents=True, exist_ok=True)
        mod = root/"mod"
        shutil.copytree(args.mod, mod, ignore=shutil.ignore_patterns("tre_steam*", "plugin", "extras", "*.pdb"))
        extension, = (build_a/"bin").rglob("Arma2TS.dll")
        shutil.copyfile(extension, mod/"tre_arma_x64.dll")
        if link.is_junction():
            link.rmdir()  # left by a run that was ended; removes only the link
        subprocess.run(["cmd", "/c", "mklink", "/J", str(link), str(mod)], check=True, stdout=subprocess.DEVNULL)
        stack.callback(link.rmdir)

        (root/"server").mkdir()
        (root/"server"/"manpack-server.toml").write_text(
            f'name = "Test"\nlisten = "{address}"\nopen_port = false\n[[channel]]\nname = "Lobby"\n'
            '[[channel]]\nname = "ACRE shakedown"\npassword = "acre"\n', encoding="utf-8")
        servers = []

        def start_server():
            if servers:
                servers[-1].kill()
                servers[-1].wait()
            servers.append(subprocess.Popen([str(manpack/"manpack-server.exe"), str(root/"server")],
                                            stdout=subprocess.PIPE, text=True))
            servers[-1].stdout.readline()
        start_server()
        stack.callback(lambda: servers[-1].kill())
        voices = {"p1": Voice("p1", build_a, manpack, address, root, stack),
                  "p2": Voice("p2", build_b, manpack, address, root, stack)}
        for voice in voices.values():
            assert voice.wait(lambda v=voice: v.logged("TRE is ready"), 15), voice.lines

        exit_code, answer = game.shakedown("session", "start", "--setup", args.setup, timeout=400)
        try:
            assert exit_code == 0, answer
            print(f"The games are ready after {time.monotonic()-started:.0f} s", flush=True)
            play(game, voices, syllables(123), out, start_server)
            _, errors = game.shakedown("errors")
            (out/"errors.json").write_text(json.dumps(errors, indent=1), encoding="utf-8")
            found = errors if isinstance(errors, list) else errors.get("errors", [])
            check("no script errors", not found, json.dumps(found)[:1500] if found else "")
        except AssertionError as error:
            check("the test ran to its end", False, str(error)[:3000])
        finally:
            for machine in ("server", "p1", "p2"):
                _, log = game.shakedown("logs", "--machine", machine)
                (out/f"{machine}-game.json").write_text(json.dumps(log, indent=1), encoding="utf-8")
            game.shakedown("session", "stop", timeout=120)
            left = all([v.wait(lambda v=v: v.state()["in_game"] == 0 and v.state()["channel"] == 1, 15) for v in voices.values()])
            check("after the game both are back in the lobby, and Manpack knows", left)
            for machine, voice in voices.items():
                (out/f"{machine}-manpack.log").write_text("\n".join(voice.lines), encoding="utf-8")
                (out/f"{machine}-plugin.log").write_text(voice.plugin_log(), encoding="utf-8")
    print(f"{time.monotonic()-started:.0f} s. "+("Failed: "+", ".join(failures) if failures else "All passed"))
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
