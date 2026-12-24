"""TRE in Manpack: two players, each with their own Manpack client, TRE plugin and "game", on a real Manpack server.

Needs two TRE test builds, A with TRE_TEST_BUILD=ON and B also with TRE_SECOND_CLIENT=ON (target Arma2TS ACRE2Manpack),
and from the Manpack repository
  cargo build --release -p manpack-server -p manpack-headless
Run python test_manpack.py BUILD_A BUILD_B MANPACK_RELEASE_FOLDER [OUTPUT]. Takes about a minute. The voices travel
through the real network code and the real Opus codec; only the sound devices and Arma are missing. The game sound for the
radio background is played on this PC's speakers for a few seconds, very quietly.
With OUTPUT, the recordings and the plugins' logs are kept there.
"""
from array import array
from contextlib import ExitStack
import ctypes as ct
import os
from pathlib import Path
import queue
import re
import shutil
import socket
import subprocess
import sys
import tempfile
import threading
import time
import winsound

from test_duplex import CALLBACK, RATE, correlation, db, envelope, motor, read_wav, syllables, wav

RADIO, DIGITAL_RADIO = "ACRE_PRC152_ID_1", "ACRE_PRC343_ID_1"
failures = []


def check(name, ok, detail=""):
    print(f"{'PASS' if ok else 'FAIL'} {name}{f'  {detail}' if detail else ''}", flush=True)
    if not ok:
        failures.append(name)


class Player:
    def __init__(self, name, build, manpack, server, root, stack):
        self.work = root/name
        (self.work/"local"/"Arma 3").mkdir(parents=True)

        def binary(file):
            path, = (build/"bin").rglob(file)
            return str(path)
        self.plugin = binary("ACRE2Manpack.dll")
        self.arma = ct.WinDLL(binary("Arma2TS.dll"))
        self.arma.RVExtensionArgs.argtypes = [ct.c_char_p, ct.c_int, ct.c_char_p, ct.POINTER(ct.c_char_p), ct.c_int]
        self.got = []  # what the game heard from the plugin
        self.callback = CALLBACK(self.on_message)
        self.arma.RVExtensionRegisterCallback(self.callback)
        self.lines = []
        self.proc = subprocess.Popen([str(manpack/"manpack-headless.exe"), server, str(self.work), self.plugin],
                                     env=dict(os.environ, LOCALAPPDATA=str(self.work/"local")), stdin=subprocess.PIPE,
                                     stdout=subprocess.PIPE, stderr=subprocess.STDOUT, encoding="utf-8")
        self.reader = threading.Thread(target=self.read, daemon=True)
        self.reader.start()
        stack.callback(self.close)
        self.gate = "0,0,0,,"
        self.playing = False
        self.lock = threading.Lock()
        self.pinger = threading.Thread(target=self.keep_alive, daemon=True)
        self.pinger.start()

    def on_message(self, name, function, data):
        self.got.append((data or b"").decode())
        return 50

    def read(self):
        for line in self.proc.stdout:
            self.lines.append(line.rstrip("\n"))
        self.lines.append("exited")

    # ------------------------------------------------ the game
    def call(self, cmd, *msgs):
        with self.lock:
            args = (ct.c_char_p * max(1, len(msgs)))(*(f'"{s}"'.encode() for s in msgs))
            return self.arma.RVExtensionArgs(ct.create_string_buffer(20480), 20480, cmd.encode(), args, len(msgs))

    def keep_alive(self):
        while self.proc.poll() is None:
            if self.playing:
                self.call("send", "ping:", "setRadioBackground:"+self.gate)
            time.sleep(.5)

    def send(self, *msgs):
        code = self.call("send", *msgs)
        assert code in (0, -2), f"the game's connection failed: {code}"

    def start_game(self, net_id):
        assert self.wait(lambda: self.call("connect") == 0, 10), "no pipe to the plugin"
        mark = len(self.got)
        # A pong needs both pipes
        assert self.wait(lambda: self.call("send", "ping:") == 0 and self.heard("pong:", mark), 6), "no answer to the game"
        self.playing = True
        self.send(f"getClientID:{net_id},")
        assert self.wait(lambda: self.heard("handleGetClientID:", mark), 3)

    def end_game(self):
        self.playing = False
        self.call("close")

    def heard(self, prefix, mark=0):
        return next((m for m in self.got[mark:] if m.startswith(prefix)), None)

    # ------------------------------------------------ Manpack
    @staticmethod
    def wait(done, seconds):
        end = time.monotonic()+seconds
        while time.monotonic() < end:
            if done():
                return True
            time.sleep(.005)
        return False

    def run(self, command, seconds=15):
        mark = len(self.lines)
        self.proc.stdin.write(command+"\n")
        self.proc.stdin.flush()
        done = self.wait(lambda: any(x.endswith("done "+command) or x == "exited" for x in self.lines[mark:]), seconds)
        assert done and "exited" not in self.lines[mark:], (command, self.lines[-20:])
        return self.lines[mark:]

    def state(self):
        # The plugin's log can end up in front of an answer on the same line
        line = next(found for found in map(re.compile(r"state( \d+){5}$").search, self.run("state")) if found)
        return dict(zip(("id", "channel", "sending", "talking", "in_game"), map(int, line.group().split()[1:])))

    def logged(self, text, mark=0):
        return any(text in line for line in self.lines[mark:])

    def close(self):
        self.end_game()
        try:
            self.proc.stdin.write("quit\n")
            self.proc.stdin.close()
            self.proc.wait(timeout=15)
        except (OSError, subprocess.TimeoutExpired):
            failures.append(f"{self.work.name} did not quit")
            self.proc.kill()
            self.proc.wait()
        self.reader.join()
        if self.proc.returncode:
            failures.append(f"{self.work.name} ended with {self.proc.returncode}")

    def plugin_log(self):
        path, = (self.work/"local"/"Arma 3").glob("*.log")
        return path.read_text(errors="replace")


def expect(player, prefix, mark, name, seconds=3):
    ok = player.wait(lambda: player.heard(prefix, mark), seconds)
    check(name, ok, "" if ok else f"{prefix!r} not in {player.got[mark:]}")


def compare(mic, heard):
    """Likeness of the voice in the worse ear, its level, and the level of the last 200 ms."""
    ref = envelope(mic)
    best = 0
    for ear in range(2):
        levels = envelope(heard[ear::2])
        score = max(correlation(ref, levels[lag:]+[0]*(len(ref)+13)) for lag in range(0, 40, 10))
        best = score if ear == 0 else min(best, score)
    return best, db(min(max(envelope(heard[e::2])) for e in range(2))), db(max(map(abs, heard[-19200:])))


def talk(talker, listener, mic, out, name, end):
    """Says mic, calls end(), and returns what the listener's speakers played."""
    wav(talker.work/"mic.wav", mic)
    listener.run("record")
    talker.run(f"say {talker.work/'mic.wav'}")
    time.sleep(.15)
    end()
    time.sleep(.5)
    listener.run(f"stop {out/(name+'.wav')}")
    return read_wav(out/(name+".wav"))


def radio(ident, quality=1, model=103):
    return f"updateSpeakingData:r,{ident},0,1,1,{quality},{model},0,0,0,0,1,"


def direct(ident):
    return f"updateSpeakingData:d,{ident},0,1,1,1,0,0,1,0,1,0,"


def transmissions(a, b, mic, out):
    ident = a.state()["id"]
    for name, unit, model in (("radio", RADIO, 103), ("digital-radio", DIGITAL_RADIO, 35)):
        mark = len(b.got)
        own = len(a.got)
        a.send(f"startRadioSpeaking:{unit},")
        expect(b, f"remoteStartSpeaking:{ident},0,1:1,1,{unit}", mark, f"{name}: the start reaches the other game")
        expect(a, f"remoteStartSpeaking:{ident},0,1:1,1,{unit}", own, f"{name}: and the talker's own game")
        b.send(radio(ident, model=model))
        heard = talk(a, b, mic, out, name, lambda: a.send("stopRadioSpeaking:"))
        expect(b, f"remoteStopSpeaking:{ident},", mark, f"{name}: the stop reaches the other game")
        expect(a, f"remoteStopSpeaking:{ident},", own, f"{name}: and the talker's own game, which frees the radio")
        score, level, tail = compare(mic, heard)
        check(f"{name}: heard, then silence", score > .6 and level > -50 and tail < -60,
              f"likeness {score:.2f}, {level:.0f} dBFS, afterwards {tail:.0f} dBFS")
        check(f"{name}: microphone closed afterwards", not a.state()["sending"])

    mark = len(b.got)
    a.send(f"startRadioSpeaking:{RADIO},")
    expect(b, "remoteStartSpeaking:", mark, "out of range: start")
    heard = talk(a, b, mic, out, "out-of-range", lambda: a.send("stopRadioSpeaking:"))
    check("out of range: silence", db(max(map(abs, heard))) < -60, f"{db(max(map(abs, heard))):.0f} dBFS")


def direct_speech(a, b, mic, out):
    ident = a.state()["id"]
    for mode in ("ptt", "voice"):
        a.run("mode "+mode)
        mark = len(b.got)
        if mode == "ptt":
            a.run("key 1")
            expect(b, f"remoteStartSpeaking:{ident},0,1:1,0,", mark, "direct speech: start")
            b.send(direct(ident))
            heard = talk(a, b, mic, out, "direct", lambda: a.run("key 0"))
            score, level, tail = compare(mic, heard)
            check("direct speech: heard, then silence", score > .6 and level > -50 and tail < -60,
                  f"likeness {score:.2f}, {level:.0f} dBFS, afterwards {tail:.0f} dBFS")
        else:
            wav(a.work/"mic.wav", mic)
            a.run(f"say {a.work/'mic.wav'}")
            expect(b, f"remoteStartSpeaking:{ident},0,1:1,0,", mark, "voice activation: start")
        expect(b, f"remoteStopSpeaking:{ident},", mark, f"{mode}: stop")
    a.run("mode ptt")

    # The radio key while already speaking directly, let go of first: radio replaces direct speech and hands it back
    mark = len(b.got)
    a.run("key 1")
    a.wait(lambda: b.heard("remoteStartSpeaking:", mark), 3)
    a.send(f"startRadioSpeaking:{RADIO},")
    time.sleep(.3)
    a.send("stopRadioSpeaking:")
    time.sleep(.3)
    a.run("key 0")
    time.sleep(.3)
    kinds = [(m.split(":")[0][6:11], m.split(",")[3 if "Start" in m else 2]) for m in b.got[mark:] if "remoteSt" in m]
    wanted = [("Start", "0"), ("StopS", "0"), ("Start", "1"), ("StopS", "1"), ("Start", "0"), ("StopS", "0")]
    check("radio during direct speech, radio released first", kinds == wanted, str(kinds))

    # The other way round: the microphone stays open for the radio
    mark = len(b.got)
    a.run("key 1")
    a.wait(lambda: b.heard("remoteStartSpeaking:", mark), 3)
    a.send(f"startRadioSpeaking:{RADIO},")
    time.sleep(.3)
    a.run("key 0")
    time.sleep(.3)
    open_for_radio = a.state()["sending"]
    a.send("stopRadioSpeaking:")
    time.sleep(.3)
    kinds = [(m.split(":")[0][6:11], m.split(",")[3 if "Start" in m else 2]) for m in b.got[mark:] if "remoteSt" in m]
    check("radio during direct speech, radio released last",
          open_for_radio and kinds == wanted[:4] and not a.state()["sending"], str(kinds))


def mutes(a, b, mic, out):
    ident = a.state()["id"]
    mark = len(b.got)
    a.run("key 1")
    a.wait(lambda: b.heard("remoteStartSpeaking:", mark), 3)
    a.send("localMute:1,")
    closed = a.wait(lambda: not a.state()["sending"], 2)
    expect(b, f"remoteStopSpeaking:{ident},", mark, "a player muted by the game stops speaking")
    time.sleep(.3)
    starts = sum(m.startswith("remoteStartSpeaking:") for m in b.got[mark:])
    check("a player muted by the game stays silent", closed and starts == 1)
    mark = len(b.got)
    a.send("localMute:0,")
    expect(b, "remoteStartSpeaking:", mark, "unmuted with the key still held: speaking again")
    b.send(direct(ident), f"setMuted:{ident},1,")
    time.sleep(.2)
    heard = talk(a, b, mic[:RATE//2], out, "muted", lambda: b.send(f"setMuted:{ident},0,"))
    check("a voice muted by the game is not heard", db(max(map(abs, heard[:RATE//2]))) < -60)
    heard = talk(a, b, mic, out, "unmuted", lambda: a.run("key 0"))
    check("and heard again after unmuting", compare(mic, heard)[0] > .6)


def background(a, b, mic, out):
    ident = a.state()["id"]
    game = a.work/"game.wav"
    wav(game, motor(True))
    for player in (a, b):
        player.gate = "1,1,10,,0.5,0,"
        player.send("setRadioBackground:"+player.gate)
    winsound.PlaySound(str(game), winsound.SND_FILENAME | winsound.SND_ASYNC | winsound.SND_LOOP)
    try:
        time.sleep(1.5)
        mark = len(b.got)
        a.send(f"startRadioSpeaking:{RADIO},")
        a.wait(lambda: b.heard("remoteStartSpeaking:", mark), 3)
        b.send(radio(ident))
        heard = talk(a, b, mic, out, "background", lambda: a.send("stopRadioSpeaking:"))
    finally:
        winsound.PlaySound(None, 0)
    for player in (a, b):
        player.gate = "0,0,0,,"
    sent = re.findall(r"Radio transmission ended: .*?sounding (\d+)%, .*?rms (-?\d+) dBFS", a.plugin_log())
    arrived = re.findall(rf"Radio from client {ident} ended: .*?rms (-?\d+) dBFS", b.plugin_log())
    ok = bool(sent and arrived) and int(sent[-1][0]) > 40 and abs(int(sent[-1][1])-int(arrived[-1])) <= 6
    check("battlefield sound arrives through Manpack's codec at the level it was sent", ok, f"sent {sent}, arrived {arrived}")
    check("battlefield sound does not hide the voice", compare(mic, heard)[0] > .6)


def channels(a, b):
    ident = a.state()["id"]
    mark = len(b.got)
    a.send(f"startRadioSpeaking:{RADIO},")
    a.wait(lambda: b.heard("remoteStartSpeaking:", mark), 3)
    codes = [" ".join(str(ord(c)) for c in text) for text in ("Hadművelet", "jelszó", "Server")]
    a.send("setTs3ChannelDetails:"+",".join(codes)+",")
    check("the mission's channel and password", a.wait(lambda: a.state()["channel"] == 3, 4))
    expect(b, f"remoteStopSpeaking:{ident},", mark, "a talker who leaves the channel is no longer heard")
    a.send("stopRadioSpeaking:")
    a.send("setTs3ChannelDetails:,,"+" ".join(str(ord(c)) for c in "Night Ops")+",")
    check("the channel that fits the server's name", a.wait(lambda: a.state()["channel"] == 2, 4))
    check("Manpack knows that the player is in the game", a.state()["in_game"])
    a.end_game()
    check("back to the old channel after the game", a.wait(lambda: a.state()["channel"] == 1, 8))
    check("and that they left it", a.wait(lambda: not a.state()["in_game"], 3))


def without_game(a, b, mic, out):
    b.end_game()
    time.sleep(.5)
    a.run("key 1")
    heard = talk(a, b, mic, out, "no-game", lambda: a.run("key 0"))
    score, level, _ = compare(mic, heard)
    check("without the game it is an ordinary voice chat", score > .9 and level > -30, f"likeness {score:.2f}, {level:.0f} dBFS")


def plugin_restart(a):
    mark = len(a.lines)
    a.run(f"unload {a.plugin}")
    check("the plugin unloads", a.wait(lambda: a.logged("Plugin TRE unloaded", mark), 5))
    # Somebody else serves the game, like TRE in TeamSpeak
    pipe = ct.windll.kernel32.CreateNamedPipeW(r"\\.\pipe\tre_comm_pipe_fromTS_tretest", 3, 4, 1, 64, 64, 0, None)
    assert pipe != -1
    mark = len(a.lines)
    a.run(f"load {a.plugin}")
    check("another voice app has the game: a warning", a.wait(lambda: a.logged("Another program is connected", mark), 6))
    check("and TRE waits", not a.logged("TRE is ready", mark))
    ct.windll.kernel32.CloseHandle(pipe)
    check("TRE starts when it is gone", a.wait(lambda: a.logged("TRE is ready", mark), 3))
    a.start_game("1:1")
    check("the game connects again", True)


def server_restart(server, players, start_server):
    marks = [len(p.lines) for p in players]
    server.kill()
    server.wait()
    server = start_server()
    ready = all(p.wait(lambda: p.logged("TRE is ready", m), 25) for p, m in zip(players, marks))
    check("both are back after a server restart", ready)
    for number, player in enumerate(players, 1):
        player.start_game(f"{number}:1")
    a, b = players
    mark = len(b.got)
    a.send(f"startRadioSpeaking:{RADIO},")
    expect(b, f"remoteStartSpeaking:{a.state()['id']},0,1:1,1,", mark, "and hear each other's radio")
    a.send("stopRadioSpeaking:")


def main():
    build_a, build_b, manpack = (Path(x).resolve() for x in sys.argv[1:4])
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as free:
        free.bind(("127.0.0.1", 0))
        address = f"127.0.0.1:{free.getsockname()[1]}"
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as tmp:
        root = Path(tmp)
        out = Path(sys.argv[4]).resolve() if len(sys.argv) > 4 else root/"out"
        out.mkdir(parents=True, exist_ok=True)
        (root/"server").mkdir()
        (root/"server"/"manpack-server.toml").write_text(
            f'name = "Test"\nlisten = "{address}"\n[[channel]]\nname = "Lobby"\n[[channel]]\nname = "ACRE Night Ops"\n'
            'password = "acre"\n[[channel]]\nname = "Hadművelet"\npassword = "jelszó"\n', encoding="utf-8")
        servers = []

        def start_server():
            servers.append(subprocess.Popen([str(manpack/"manpack-server.exe"), str(root/"server")],
                                            stdout=subprocess.PIPE, text=True))
            servers[-1].stdout.readline()
            return servers[-1]
        server = start_server()
        try:
            with ExitStack() as stack:
                a = Player("A", build_a, manpack, address, root, stack)
                b = Player("B", build_b, manpack, address, root, stack)
                try:
                    for number, player in enumerate((a, b), 1):
                        assert player.wait(lambda: player.logged("TRE is ready"), 15), player.lines
                        player.start_game(f"{number}:1")
                    mic = syllables(123)
                    transmissions(a, b, mic, out)
                    direct_speech(a, b, mic, out)
                    mutes(a, b, mic, out)
                    background(a, b, mic, out)
                    channels(a, b)
                    without_game(a, b, mic, out)
                    plugin_restart(a)
                    server_restart(server, (a, b), start_server)
                finally:
                    for player in (a, b):
                        for path in (player.work/"local"/"Arma 3").glob("*.log"):
                            shutil.copyfile(path, out/f"{player.work.name}-{path.name}")
                        (out/f"{player.work.name}-manpack.log").write_text("\n".join(player.lines), encoding="utf-8")
        finally:
            for process in servers:
                process.kill()
                process.wait()
    print("Failed: "+", ".join(failures) if failures else "All passed")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
