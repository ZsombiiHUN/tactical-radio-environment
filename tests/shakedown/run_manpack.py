"""Two players in the real game, each with their own Manpack: a dedicated Arma server, two Arma clients, a Manpack server
and two Manpack clients without a window, all on this PC. A recorded voice goes into one player's microphone, and what
the other player's headphones would play is recorded and compared with it. The scenes are in scenes.py.

Needs Shakedown (github.com/casvanluijtelaar/shakedown), a shakedown.local.toml next to this file with the folders of the
game, CBA, ACE and of the mod under test, which must be <game>/@tre_manpack_test (this script makes and removes that link),
and what extensions/tests/test_manpack.py needs. Steam must be running, and no other game.

Usage: python -B run_manpack.py SHAKEDOWN_EXE MOD_FOLDER BUILD_A BUILD_B MANPACK_RELEASE_FOLDER
                                [--setup mp|mp-ace] [--only SCENE,SCENE...] [--logs DIR]
MOD_FOLDER is a HEMTT build; its tre_arma_x64.dll is replaced by the one of BUILD_A in a copy, and its tre_steam DLLs, which
would install the plugin into the real TeamSpeak and Manpack, are left out.
"""
import argparse
import ctypes
from contextlib import ExitStack, contextmanager
import json
import os
from pathlib import Path
import shutil
import socket
import statistics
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
import scenes  # noqa: E402

LINK = "@tre_manpack_test"
CHANNEL = "ACRE shakedown"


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


def compare(mic, heard):
    """Likeness of the voice in the worse ear, its level, and the level of the last 200 ms. Commands to the game take a
    while, so the voice may start anywhere in the recording."""
    ref = envelope(mic)
    ears = [envelope(heard[ear::2]) for ear in range(2)]
    score = min(max(correlation(ref, levels[lag:]+[0]*(len(ref)+13)) for lag in range(0, len(levels)-len(ref)//2, 2))
                for levels in ears)
    return score, db(min(map(max, ears))), loudest(heard[-19200:])


def loudest(samples):
    return db(max(map(abs, samples)))


def tone(samples, pitch=123):
    """How much of the loud parts repeats at the voice's pitch: near 1 for the test voice, lower when it is garbled."""
    left = samples[::2]
    size, best = 1920, []
    for start in range(0, len(left)-2*size, size):
        block = left[start:start+size]
        if db(max(map(abs, block))) < -45:
            continue
        lags = range(round(48000/pitch*.9), round(48000/pitch*1.1), 4)
        best.append(max(statistics.correlation(block, left[start+lag:start+lag+size]) for lag in lags))
    return statistics.fmean(best) if best else 0


class Test:
    """The running games and voices, and what the scenes do with them."""
    # How a player starts and stops talking: SQF for the game, or None for Manpack's own talk key
    WAYS = {
        "nothing": ("", ""),
        "key": None,
        "key held": None,
        "radio 1": ("[0] call tre_sys_core_fnc_handleMultiPttKeyPress", "[0] call tre_sys_core_fnc_handleMultiPttKeyPressUp"),
        "radio 2": ("[1] call tre_sys_core_fnc_handleMultiPttKeyPress", "[1] call tre_sys_core_fnc_handleMultiPttKeyPressUp"),
        "radio": ("[-1] call tre_sys_core_fnc_handleMultiPttKeyPress", "[-1] call tre_sys_core_fnc_handleMultiPttKeyPressUp"),
    }

    def __init__(self, game, voices, out, restart_server, crowd):
        self.game, self.voices, self.out = game, voices, out
        self.restart_server, self.crowd = restart_server, crowd
        self.mic = syllables(123)
        self.ids = {}
        for voice in voices.values():
            wav(voice.work/"mic.wav", self.mic)

    loudest = staticmethod(loudest)
    tone = staticmethod(tone)
    read_wav = staticmethod(read_wav)

    def compare(self, samples):
        return compare(self.mic, samples)

    def talk_key(self, machine, way, down):
        if way == "key held" and down:
            return  # the scene pressed it before
        if self.WAYS.get(way, way) is None:
            self.voices[machine].run(f"key {int(down)}")
        else:
            code = self.WAYS.get(way, way)[not down]
            if code:
                self.game.run(machine, "!"+code)

    def record(self, name, talker, listener, way):
        """What the listener hears while the talker says the recorded voice. way: a name in WAYS, or two pieces of SQF."""
        path = self.out/(name.replace(":", "").replace("/", "-")+".wav")
        self.voices[listener].run("record")
        self.talk_key(talker, way, True)
        time.sleep(.2)
        self.voices[talker].run(f"say {self.voices[talker].work/'mic.wav'}")
        self.talk_key(talker, way, False)
        time.sleep(1)
        self.voices[listener].run(f"stop {path}")
        return read_wav(path)

    def heard(self, name, talker, listener, way, least=-50):
        score, level, tail = compare(self.mic, self.record(name, talker, listener, way))
        check(f"{name}: heard, then silence", score > .6 and level > least and tail < -50,
              f"likeness {score:.2f}, {level:.0f} dBFS, afterwards {tail:.0f} dBFS")
        return level

    def silent(self, name, talker, listener, way, most=-60):
        level = loudest(self.record(name, talker, listener, way))
        check(f"{name}: not heard", level < most, f"{level:.0f} dBFS")


def connected(t):
    """TRE and Manpack found each other, on both sides."""
    for machine, voice in t.voices.items():
        ready = t.game.wait(machine, "missionNamespace getVariable ['ACRE_CORE_INIT', false]", 90)
        check(f"{machine}: TRE starts with Manpack", ready)
        # Somebody who clicks into a window or types must not move the player or press a key in the game
        t.game.run(machine, "!closeDialog 0; disableUserInput true; 1")
        state = voice.state()
        check(f"{machine}: the game has its player's own Manpack", t.game.run(machine, "tre_sys_core_ts3id") == state["id"], str(state))
        check(f"{machine}: Manpack knows about the game", state["in_game"] == 1)
        check(f"{machine}: moved to the mission's channel", voice.wait(lambda v=voice: v.state()["channel"] == 2, 10))
        t.game.run(machine, "![] call tre_sys_core_fnc_updateVOIPInfo")
        check(f"{machine}: the game knows the channel", t.game.wait(machine, f"(call tre_api_fnc_getVOIPChannelName) == '{CHANNEL}'"))
        check(f"{machine}: no version warning", t.game.run(machine, "ACRE_HAS_WARNED") is False,
              str(t.game.run(machine, "tre_sys_core_pluginVersion")))
    t.ids = scenes.give_radios(t)
    everything = [radio for ids in t.ids.values() for radio in ids.values()]
    check("every radio has an ID of its own", len(set(everything)) == len(everything), str(everything))


@contextmanager
def two_players(args):
    """Yields a Test with everything running. Stops and removes all of it, and checks that the players are let go."""
    build_a, build_b, manpack = (p.resolve() for p in (args.build_a, args.build_b, args.manpack))
    local = tomllib.loads((HERE/"shakedown.local.toml").read_text(encoding="utf-8"))
    link = Path(local["game"])/LINK
    game = Game(args.shakedown.resolve())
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
            f'name = "Test"\nlisten = "{address}"\nopen_port = false\nmax_per_address = 0\n'
            f'[[channel]]\nname = "Lobby"\n[[channel]]\nname = "{CHANNEL}"\n', encoding="utf-8")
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

        @contextmanager
        def crowd(count):
            """People in the mission's channel who do not run TRE."""
            people = []
            try:
                for n in range(count):
                    folder = root/f"Visitor {n+1}"
                    folder.mkdir(exist_ok=True)
                    people.append(subprocess.Popen([str(manpack/"manpack-headless.exe"), address, str(folder)],
                                                   stdin=subprocess.PIPE, stdout=subprocess.DEVNULL, text=True))
                yield people
            finally:
                for person in people:
                    person.kill()
                    person.wait()

        voices = {"p1": Voice("p1", build_a, manpack, address, root, stack),
                  "p2": Voice("p2", build_b, manpack, address, root, stack)}
        for voice in voices.values():
            assert voice.wait(lambda v=voice: v.logged("TRE is ready"), 15), voice.lines

        exit_code, answer = game.shakedown("session", "start", "--setup", args.setup, timeout=400)
        try:
            assert exit_code == 0, answer
            yield Test(game, voices, out, start_server, crowd)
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


def processor_load(seconds=3):
    """How busy the PC is, in percent."""
    def read():
        idle, kernel, user = (ctypes.c_uint64() for _ in range(3))
        ctypes.windll.kernel32.GetSystemTimes(ctypes.byref(idle), ctypes.byref(kernel), ctypes.byref(user))
        return idle.value, kernel.value+user.value  # kernel includes idle
    before = read()
    time.sleep(seconds)
    after = read()
    return 100*(1-(after[0]-before[0])/(after[1]-before[1]))


def arguments(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    for name in ("shakedown", "mod", "build_a", "build_b", "manpack"):
        parser.add_argument(name, type=Path)
    parser.add_argument("--setup", default="mp")
    parser.add_argument("--only", type=lambda names: names.split(","), default=list(scenes.SCENES),
                        help="some of: "+", ".join(scenes.SCENES))
    parser.add_argument("--logs", type=Path)
    args = parser.parse_args(argv)
    unknown = set(args.only)-set(scenes.SCENES)
    if unknown:
        parser.error(f"no such scene: {', '.join(sorted(unknown))}")
    return args


def main():
    args = arguments()
    load = processor_load()
    print(f"Processor load before the start: {load:.0f}%"
          + (". Too busy: voices will break up and scenes fail for no reason of TRE's" if load > 60 else ""), flush=True)
    started = time.monotonic()
    with two_players(args) as test:
        print(f"The games are ready after {time.monotonic()-started:.0f} s", flush=True)
        connected(test)
        for name in args.only:
            began = time.monotonic()
            print(f"-- {name}", flush=True)
            try:
                scenes.SCENES[name](test)
            except AssertionError as error:
                check(f"{name} ran to its end", False, str(error)[:3000])
            print(f"   {time.monotonic()-began:.0f} s", flush=True)
    print(f"{time.monotonic()-started:.0f} s. "+("Failed: "+", ".join(failures) if failures else "All passed"))
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
