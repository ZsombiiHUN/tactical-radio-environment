"""Two TRE test builds, A with TRE_TEST_BUILD=ON, B also with TRE_SECOND_CLIENT=ON.
Build ts_host, Arma2TS and ACRE2TS in each. Run python test_duplex.py BUILD_A BUILD_B OUTPUT.
Needs Windows audio for background capture. No live TeamSpeak, network codec or Arma mission.
"""
from array import array
from contextlib import ExitStack
import csv
import ctypes as ct
import math
import os
from pathlib import Path
import queue
import random
import re
import shutil
import statistics
import subprocess
import sys
import tempfile
import threading
import time
import wave
import winsound

RATE = 48000
META = r"<ACRE>Version: 1.1.1.1\nArma Connected: Yes\nMod: TRE\n3D Audio: On\nRadio Background: Yes</ACRE>"
CALLBACK = ct.CFUNCTYPE(ct.c_int, ct.c_char_p, ct.c_char_p, ct.c_char_p)


def wav(path, samples, channels=1):
    with wave.open(str(path), "wb") as w:
        w.setparams((channels, 2, RATE, 0, "NONE", ""))
        w.writeframes(samples.tobytes())


def syllables(pitch):
    # Four voiced syllables with distinct vowel formants, timing and pitch contours.
    out = array("h", [0]) * 4800
    for ms, f1, f2, f3 in [(220, 730, 1090, 2440), (150, 300, 2250, 2900),
                            (270, 500, 900, 2450), (190, 550, 1700, 2500)]:
        n = ms * 48
        harmonics = [(h, sum(a * math.exp(-((pitch*h-f)/bw)**2)
                             for f, bw, a in [(f1, 120, 1), (f2, 170, .6), (f3, 230, .3)]))
                     for h in range(1, int(3500/pitch))]
        phase = 0
        for i in range(n):
            x = i/n
            phase += math.tau*pitch*(1.06-.13*x)/RATE
            value = sum(a*math.sin(phase*h) for h, a in harmonics)
            out.append(round(2700*value*math.sin(math.pi*x)**.6))
        out.extend([0]*4800)
    return out


def motor(rotor):
    rng = random.Random(31)
    noise = 0
    out = array("h")
    for i in range(RATE):
        t = math.tau*i/RATE
        noise = .92*noise + rng.uniform(-1, 1)
        value = (math.sin(320*t) + .55*math.sin(640*t) + .4*noise)
        if rotor:
            value *= .25 + .75*math.sin(8*t)**4
        out.append(round(90*value))
    return out


class Client:
    def __init__(self, build, root, ident, stack):
        self.id = ident
        self.work = root/str(ident)
        (self.work/"Arma 3").mkdir(parents=True)
        def binary(name):
            path, = (build/"bin").rglob(name)
            return str(path)
        self.dll = ct.WinDLL(binary("Arma2TS.dll"))
        self.callback = CALLBACK(lambda *args: 50)
        self.dll.RVExtensionRegisterCallback(self.callback)
        self.dll.RVExtensionArgs.argtypes = [ct.c_char_p, ct.c_int, ct.c_char_p, ct.POINTER(ct.c_char_p), ct.c_int]
        self.gate = "0,0,0,,"
        self.proc = subprocess.Popen([binary("ts_host.exe"), binary("ACRE2TS.dll"), "600",
                                     str(self.work), "--channel", "5", "10", META]
                                     + ["--second" if ident == 2 else "--duplex"], cwd=self.work,
                                     env=dict(os.environ, LOCALAPPDATA=str(self.work)),
                                     stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                     stderr=subprocess.STDOUT, text=True)
        self.lines = queue.Queue()
        self.commands = queue.Queue()
        self.reader = threading.Thread(target=self.read, daemon=True)
        self.reader.start()
        stack.callback(self.close)
        for _ in range(150):
            if self.call("connect") == 0:
                return
            time.sleep(.1)
        raise RuntimeError(f"client {ident} failed to connect")

    def read(self):
        for line in self.proc.stdout:
            if line.startswith("relay ext_remote"):
                self.commands.put(line[6:].strip())
            else:
                self.lines.put(line.strip())
        self.lines.put("host exited")

    def call(self, cmd, *msgs):
        args = (ct.c_char_p * len(msgs))(*(f'"{s}"'.encode() for s in msgs))
        return self.dll.RVExtensionArgs(ct.create_string_buffer(20480), 20480, cmd.encode(), args, len(args))

    def send(self, *msgs):
        if self.call("send", *msgs) not in (0, -2):
            raise RuntimeError(f"client {self.id} pipe disconnected")

    def run(self, cmd, peer, restore=None):
        self.proc.stdin.write(cmd+"\n")
        self.proc.stdin.flush()
        if restore:
            time.sleep(1.33)
            self.send(restore)
        deadline = time.monotonic()+12
        while time.monotonic() < deadline:
            try:
                line = self.lines.get(timeout=.6)
            except queue.Empty:
                for c in (self, peer):
                    c.send("ping:", "setRadioBackground:"+c.gate)
                continue
            if line == "done "+cmd:
                return
            if line.startswith(("error ", "unknown ", "host exited")):
                raise RuntimeError((cmd, line, self.proc.poll()))
        raise TimeoutError(cmd)

    def close(self):
        try:
            self.call("close")
            # The reader owns stdout until EOF. communicate() would race it.
            self.proc.stdin.write("quit\n")
            self.proc.stdin.close()
            self.proc.wait(timeout=10)
        except (OSError, subprocess.TimeoutExpired):
            self.proc.kill()
            self.proc.wait()
        finally:
            self.reader.join()
            self.proc.stdout.close()


def envelope(signal):
    return [math.sqrt(statistics.fmean(x*x for x in signal[i:i+480]))
            for i in range(0, len(signal), 480)]


def db(x):
    return 20*math.log10(max(1, x)/32768)


def transmit(tx, rx, mic, name, radio, quality, folder, bg=None):
    tx.gate = "1,1,10,,0.5,0," if bg else "0,0,0,,"
    tx.send("setRadioBackground:"+tx.gate)
    if bg:
        winsound.PlaySound(str(bg), winsound.SND_FILENAME | winsound.SND_ASYNC | winsound.SND_LOOP)
        time.sleep(1.3)
    (tx.work/"mic.raw").write_bytes(mic.tobytes())
    unit = f"{tx.id}:{radio.split('_')[-1]}"
    tx.send("getClientID:"+unit+",", "startRadioSpeaking:"+radio+",")
    start = tx.commands.get(timeout=3)
    while start.startswith("ext_remoteStopSpeaking:"):  # the last stop, repeated (TalkerState.h)
        start = tx.commands.get(timeout=3)
    fields = start.split(",")
    if (fields[0] != f"ext_remoteStartSpeaking:{tx.id}" or fields[2:5] != [unit, "1", radio]
            or fields[6] != str(int(bool(bg)))):
        raise RuntimeError(f"Unexpected transmission: {start}")
    time.sleep(.15)
    try:
        tx.run("transmit", rx)
    finally:
        tx.send("stopRadioSpeaking:")
        if bg:
            winsound.PlaySound(None, 0)
    wire = tx.work/"wire.raw"
    assert wire.stat().st_size == len(mic)*2
    shutil.copyfile(wire, rx.work/"wire.raw")
    stop_command = tx.commands.get(timeout=3)
    while stop_command == start:  # repeated while speaking (TalkerState.h)
        stop_command = tx.commands.get(timeout=3)
    if not stop_command.startswith(f"ext_remoteStopSpeaking:{tx.id},{unit},"):
        raise RuntimeError(stop_command)
    rx.run("command "+start, tx)
    time.sleep(.12)
    model = 35 if "343" in radio else 103  # digital profile + 2*tx + 32*rx
    def update(q):
        return f"updateSpeakingData:r,{tx.id},0,1,1,{q},{model},0,0,0,0,1,"
    rx.send(update(quality))
    time.sleep(.12)
    rx.run("receive", tx, update(1) if name.endswith("-fade") else None)
    stereo = array("h", (rx.work/"speaker.raw").read_bytes())
    assert len(stereo) == 2*len(mic)
    rx.run("command "+stop_command, tx)
    time.sleep(.1)
    rx.run("drain", tx)
    tail = array("h", (rx.work/"speaker.raw").read_bytes())
    wav(folder/(name+".wav"), stereo+tail, 2)
    # Keep both halves of a fading link in the WAV. Score the recovered half here.
    score, level, stop = measure(mic, stereo, tail, name.endswith("-fade"))
    print(name, round(score, 3), round(level, 1), round(stop, 1), flush=True)
    return [name, radio, quality, round(score, 3), round(level, 1), round(stop, 1)]


def correlation(ref, heard):
    # Allow up to 120 ms of buffering. Silence and steady noise must not pass.
    scores = []
    for delay in range(13):
        window = heard[delay:len(ref)-12+delay]
        scores.append(statistics.correlation(ref[:-12], window) if len(set(window)) > 1 else 0)
    return min(1, max(scores))


def measure(mic, stereo, tail, fade):
    if fade:
        mic = mic[len(mic)//2:]
        stereo = stereo[len(stereo)//2:]
    ref = envelope(mic)
    ears = [envelope(stereo[i::2]) for i in range(2)]
    return (min(correlation(ref, ear) for ear in ears), db(min(map(max, ears))),
            db(max(map(abs, tail[-9600:]))))


def read_wav(path):
    with wave.open(str(path), "rb") as w:
        if w.getframerate() != RATE or w.getsampwidth() != 2:
            raise ValueError(path)
        return array("h", w.readframes(w.getnframes()))


def verify(out):
    errors = []
    with (out/"results.csv").open(newline="") as f:
        rows = list(csv.reader(f))
    if len(rows) != 23:
        raise RuntimeError("Expected 22 recorded transmissions")
    for row in rows[1:]:
        name = row[0]
        mic = read_wav(out/(name[:3]+"-mic.wav"))
        audio = read_wav(out/(name+".wav"))
        fade = name.endswith("-fade")
        if len(audio) != 2*(len(mic)*(2 if fade else 1)+RATE//4):
            raise RuntimeError(f"Truncated audio: {name}")
        split = len(audio)-RATE//2
        score, level, tail = measure(mic*2 if fade else mic, audio[:split], audio[split:], fade)
        row[3:] = [round(score, 3), round(level, 1), round(tail, 1)]
        # Smoke-test limits for this synthetic fixture, not a percent of words understood.
        if tail > -60 or level < -50 or (not name.endswith("-weak") and score < .60):
            errors.append(name)
        if fade:
            weak = correlation(envelope(mic), envelope(audio[:2*len(mic):2]))
            print(name, "same PTT", round(weak, 3), "->", round(score, 3))
            if score < weak+.15:
                errors.append(name+" recovery")
    with (out/"results.csv").open("w", newline="") as f:
        csv.writer(f).writerows(rows)
    logs = [(out/f"tre_plugin_tretest{suffix}.log").read_text(errors="replace") for suffix in ("", "B")]
    with (out/"background.csv").open("w", newline="") as f:
        writer = csv.writer(f)
        writer.writerow(["case", "tx_voice_dbfs", "rx_background_rms_dbfs", "gap_db", "tx_sounding_percent"])
        for i, tag in enumerate(("A-B", "B-A")):
            tx = re.findall(r"Radio transmission ended: .*?sounding (\d+)%, .*?voice (-?\d+) dBFS", logs[i])
            rx = re.findall(rf"Radio from client {i+1} ended: .*?rms (-?\d+) dBFS", logs[1-i])
            if len(tx) != 4 or len(rx) != 4:
                raise RuntimeError(f"{tag}: expected four background reports from each plugin")
            for case, (percent, voice), game in zip(("engine-normal","engine-quiet","rotor-normal","rotor-quiet"), tx, rx):
                gap = int(voice)-int(game)
                writer.writerow([tag+"-"+case, voice, game, gap, percent])
                if int(percent) < 40 or int(game) < -70 or gap <= 0:
                    errors.append(tag+"-"+case+" background")
    if errors:
        raise RuntimeError("Failed: "+", ".join(errors))
    print("22 transmissions checked in both ears, 8 background reports matched")


def main():
    if len(sys.argv) == 3 and sys.argv[1] == "--verify":
        verify(Path(sys.argv[2]))
        return
    a, b, out = map(lambda x: Path(x).resolve(), sys.argv[1:])
    out.mkdir(exist_ok=True, parents=True)
    rows = []
    with tempfile.TemporaryDirectory() as tmp, ExitStack() as stack:
        root = Path(tmp)
        clients = [Client(build, root, i, stack) for i, build in enumerate((a,b), 1)]
        try:
            for tx, rx in [clients, clients[::-1]]:
                tag = "A-B" if tx.id == 1 else "B-A"
                mic = syllables(123 if tx.id == 1 else 178)
                wav(out/(tag+"-mic.wav"), mic)
                # 60 m, 6 m wooded ridge, antenna 1.46 m: -91.265 dBm in
                # tre_propagation_test shortWoodlandChecks, normalized over 30 dB.
                for case, ident, q in [("first",42,1), ("repeat",42,1), ("new-id",1,1),
                                       ("wood",1,(-91.265+110)/30), ("weak",1,.18), ("recovered",1,1)]:
                    rows.append(transmit(tx, rx, mic, tag+"-"+case, f"acre_prc343_id_{ident}", q, out))
                rows.append(transmit(tx, rx, mic*2, tag+"-fade", "acre_prc343_id_1", .18, out))
                for kind in ("engine", "rotor"):
                    game = root/(kind+".wav")
                    wav(game, motor(kind=="rotor"))
                    for label, gain in [("normal",1), ("quiet",.2)]:
                        voice = array("h", (round(x*gain) for x in mic))
                        rows.append(transmit(tx, rx, voice, tag+"-"+kind+"-"+label,
                                             "acre_prc152_id_1", 1, out, game))
        finally:
            for c in clients:
                for p in (c.work/"Arma 3").glob("*.log"):
                    shutil.copyfile(p, out/p.name)
            with (out/"results.csv").open("w", newline="") as f:
                writer = csv.writer(f)
                writer.writerow(["case","radio","quality","envelope_correlation","peak_frame_dbfs","tail_dbfs"])
                writer.writerows(rows)
    verify(out)


if __name__ == "__main__":
    main()
