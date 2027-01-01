"""End-to-end test of the radio background (battlefield sound on the radio) through the real plugin.

The game side is this Python process (Arma2TS.dll); the plugin (ACRE2TS.dll) runs in ts_host.exe with a fake
TeamSpeak channel (--channel). The plugin captures this process's sound through Windows (process loopback), like it
captures Arma, so the test plays a very quiet 1 kHz tone (-60 dBFS, inaudible next to anything else playing).

Checked: the talker's log says per radio transmission whether the battlefield sound went out and why not; the
captured stream carries the game sound in its band (1 kHz -> 12.5 kHz); the transmission report says what went out
and what paused it; a listener's plugin takes a band transmission apart and reports the level that arrived; a
channel codec or a listener with an older TRE stops it, with the reason in the log.

Usage: python -I test_background_e2e.py <Arma2TS.dll> <ACRE2TS.dll> <ts_host.exe> <config dir>
Exit code 1 if any check fails.
"""
import ctypes
import math
import os
import re
import struct
import subprocess
import sys
import tempfile
import threading
import time
import wave
import winsound

ARMA_DLL, PLUGIN_DLL, HOST, CONFIG = sys.argv[1:5]
RATE = 48000
OPUS_VOICE, OPUS_MUSIC = 4, 5
TRE_LISTENER = r"<ACRE>Version: 1.1.0.1\nArma Connected: Yes\nMod: TRE\n3D Audio: On\nRadio Background: Yes</ACRE>"
OLD_TRE_LISTENER = r"<ACRE>Version: 1.0.0.3\nArma Connected: Yes\nMod: TRE\n3D Audio: On</ACRE>"

failures = []


def check(name, ok, detail=""):
    print(f"{'PASS' if ok else 'FAIL'} {name}{'' if ok or not detail else '  ' + detail}")
    if not ok:
        failures.append(name)


PLUGIN_LOG = os.path.join(os.environ.get("LOCALAPPDATA", ""), "Arma 3", "tre_plugin_tretest.log")
os.makedirs(os.path.dirname(PLUGIN_LOG), exist_ok=True)


def log_size():
    return os.path.getsize(PLUGIN_LOG) if os.path.exists(PLUGIN_LOG) else 0


def log_since(mark):
    try:
        with open(PLUGIN_LOG, "rb") as f:
            f.seek(mark)
            return f.read().decode(errors="replace")
    except OSError:
        return ""


dll = ctypes.WinDLL(ARMA_DLL)
CALLBACK = ctypes.CFUNCTYPE(ctypes.c_int, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_char_p)


@CALLBACK
def on_callback(name, function, data):
    return 50


dll.RVExtensionRegisterCallback.argtypes = [CALLBACK]
dll.RVExtensionRegisterCallback(on_callback)
dll.RVExtensionArgs.restype = ctypes.c_int
dll.RVExtensionArgs.argtypes = [ctypes.c_char_p, ctypes.c_int, ctypes.c_char_p, ctypes.POINTER(ctypes.c_char_p), ctypes.c_int]


def call(function, args=()):
    out = ctypes.create_string_buffer(20480)
    quoted = ['"' + a.replace('"', '""') + '"' for a in args]
    argv = (ctypes.c_char_p * max(1, len(quoted)))(*[q.encode() for q in quoted])
    code = dll.RVExtensionArgs(out, 20480, function.encode(), argv, len(quoted))
    return out.value.decode(), code


# The gate state the "game" reports; re-sent with every keep-alive ping, like the mod does every 2 s (the plugin
# counts a game that stops reporting as a closed gate after 5 s)
gate = "1,1,10,,"


def set_gate(state):
    global gate
    gate = state
    send(f"setRadioBackground:{state}")


def keep_alive_ping():
    send("ping:", f"setRadioBackground:{gate}")


def send(*messages):
    res, code = call("send", list(messages))
    if code not in (0, -2):
        raise RuntimeError(f"send failed {code}")


def connect(timeout=15):
    start = time.perf_counter()
    while time.perf_counter() - start < timeout:
        _, code = call("connect")
        if code == 0:
            return True
        time.sleep(0.05)
    return False


class Host:
    """ts_host with a fake TeamSpeak channel, driven through stdin."""

    def __init__(self, codec, quality, listener_meta):
        self.process = subprocess.Popen([HOST, PLUGIN_DLL, "120", CONFIG, "--channel", str(codec), str(quality), listener_meta],
                                        stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        self.lines = []
        self.reader = threading.Thread(target=self._read, daemon=True)
        self.reader.start()

    def _read(self):
        for line in self.process.stdout:
            self.lines.append(line.rstrip())

    def run(self, command, timeout=30, keep_alive=True):
        """Runs a host command and waits for it, pinging the plugin so it keeps the game connected."""
        done = f"done {command}"
        before = self.lines.count(done)  # the same command may have run before
        self.process.stdin.write(command + "\n")
        self.process.stdin.flush()
        end = time.perf_counter() + timeout
        next_ping = 0.0
        while time.perf_counter() < end:
            if self.lines.count(done) > before:
                return True
            if keep_alive and time.perf_counter() >= next_ping:
                keep_alive_ping()
                next_ping = time.perf_counter() + 1.0
            time.sleep(0.02)
        return False

    def close(self):
        try:
            self.process.stdin.write("quit\n")
            self.process.stdin.flush()
            self.process.wait(timeout=60)
        except (OSError, subprocess.TimeoutExpired):
            self.process.kill()


def wait_log(pattern, timeout, mark):
    end = time.perf_counter() + timeout
    next_ping = 0.0
    while time.perf_counter() < end:
        match = re.search(pattern, log_since(mark))
        if match:
            return match
        if time.perf_counter() >= next_ping:
            keep_alive_ping()
            next_ping = time.perf_counter() + 1.0
        time.sleep(0.05)
    return None


def read_raw(path):
    with open(path, "rb") as f:
        data = f.read()
    return struct.unpack(f"<{len(data) // 2}h", data)


def tone(samples, frequency, start=0):
    """Amplitude of one frequency (Goertzel), full scale 32767 for a full-scale sine."""
    w = 2.0 * math.pi * frequency / RATE
    coefficient = 2.0 * math.cos(w)
    s1 = s2 = 0.0
    for x in samples[start:]:
        s0 = x + coefficient * s1 - s2
        s2, s1 = s1, s0
    power = s1 * s1 + s2 * s2 - coefficient * s1 * s2
    return 2.0 * math.sqrt(max(power, 0.0)) / max(1, len(samples) - start)


work = tempfile.mkdtemp(prefix="tre_bg_")
tone_wav = os.path.join(work, "tone.wav")
with wave.open(tone_wav, "wb") as w:
    w.setnchannels(1)
    w.setsampwidth(2)
    w.setframerate(RATE)
    amplitude = 32767 * 10 ** (-60 / 20)  # -60 dBFS: inaudible, but plenty for the plugin
    w.writeframes(b"".join(struct.pack("<h", int(round(amplitude * math.sin(2 * math.pi * 1000 * i / RATE)))) for i in range(RATE)))

# ------------------------------------------------------------------------------------------- talker, band on
host = Host(OPUS_MUSIC, 10, TRE_LISTENER)
time.sleep(1.5)
check("game connects to the plugin", connect())
mark = log_size()
set_gate("1,1,10,,")
capturing = wait_log(rf"capturing the sound of process {os.getpid()}\b", 5, mark)
check("capture starts for the game's process", capturing is not None)
time.sleep(1.0)
supported = not re.search(r"cannot capture the game's sound|activation failed|starting the capture failed", log_since(mark))

try:
    winsound.PlaySound(tone_wav, winsound.SND_FILENAME | winsound.SND_ASYNC | winsound.SND_LOOP)
except RuntimeError:
    pass  # no audio device: the capture checks below are skipped
time.sleep(0.5)
mark = log_size()
send("startRadioSpeaking:radio1,")
first = wait_log(r"Radio transmission: battlefield sound (on|not sent: .*)", 5, mark)
if first and "not being captured" in first.group(1):
    # No audio device (CI runners): Windows has no sound to capture, so nothing can go out
    supported = False
if supported:
    check("talker log: battlefield sound on for a radio transmission", first is not None and first.group(1) == "on", log_since(mark)[-300:])
else:
    check("talker log: says the game's sound is not captured", first is not None and "not being captured" in first.group(1), log_since(mark)[-300:])
    print("SKIP band checks: this machine cannot capture process audio")
stream = os.path.join(work, "stream.raw")
host.run(f"capture 3000 {stream}")
send("stopRadioSpeaking:")
report = wait_log(r"Radio transmission ended: ([\d.]+) s, battlefield sound allowed (\d+)%, sounding (\d+)%, peak (-?\d+) dBFS, rms (-?\d+) dBFS, voice (-?\d+) dBFS, headset (yes|no), paused by: (.*)", 5, mark)
if supported:
    check("talker log: report at the end of the transmission", report is not None, log_since(mark)[-300:])
if report and supported:
    seconds, allowed, sounding, peak = float(report.group(1)), int(report.group(2)), int(report.group(3)), int(report.group(4))
    check("talker report: whole transmission allowed, game sound in it, nothing paused it",
          2.5 < seconds < 3.5 and allowed >= 95 and sounding >= 80 and peak > -60 and report.group(8).strip() == "nothing", report.group(0))
    # The gate here is set the 1.1.0 way (no level, no headset): no headset noise-cancelling
    check("talker report: the talker's voice level, no headset when the game does not say so",
          -60 < int(report.group(6)) < 0 and report.group(7) == "no", report.group(0))
samples = read_raw(stream) if os.path.exists(stream) else ()
settle = RATE // 2
if samples and supported:
    band = tone(samples, 11500 + 1000, settle)
    mirror = tone(samples, 11500 + 3050, settle)  # mirror of 1 kHz around the band centre, shifted
    voice = tone(samples, 300, settle)
    check("captured stream: the game's 1 kHz tone goes out at 12.5 kHz, the voice stays",
          band > 10 and band > 10 * mirror and voice > 2000, f"12.5 kHz {band:.1f}, mirror {mirror:.1f}, voice {voice:.0f}")
elif not supported:
    print("SKIP stream checks: this machine cannot capture process audio")

# The gate closes during a transmission (map opened): the report names it
if supported:
    mark = log_size()
    send("startRadioSpeaking:radio1,")
    wait_log(r"Radio transmission: battlefield sound on", 5, mark)
    host.run("capture 600 nul")
    set_gate("1,0,10,map,")
    host.run("capture 600 nul")
    send("stopRadioSpeaking:")
    paused = wait_log(r"Radio transmission ended: ([\d.]+) s, battlefield sound allowed (\d+)%.*paused by: (.*)", 5, mark)
    check("talker report: map opened halfway, about half allowed and the map named as the only pause",
          paused is not None and 1.0 < float(paused.group(1)) < 1.5 and 30 <= int(paused.group(2)) <= 70 and paused.group(3).strip() == "map",
          paused.group(0) if paused else log_since(mark)[-300:])
set_gate("1,1,10,,")

try:
    winsound.PlaySound(None, 0)
except RuntimeError:
    pass

# ------------------------------------------------------------------------------------------- listener
# Client 2 transmits on the radio with the band: its stream (the one captured above) is taken apart, and the level
# that arrived is reported when it stops
if samples:
    mark = log_size()
    host.run("command ext_remoteStartSpeaking:2,0,remote_net,1,radio1,1.000000,1,")
    check("listener log: radio from a talker with the battlefield sound",
          wait_log(r"Radio from client 2: battlefield sound on", 5, mark) is not None, log_since(mark)[-300:])
    host.run(f"playback 2 {stream}")
    host.run("command ext_remoteStopSpeaking:2,remote_net,")
    received = wait_log(r"Radio from client 2 ended: battlefield sound received over ([\d.]+) s, peak (-?\d+) dBFS", 5, mark)
    check("listener log: level of what arrived", received is not None, log_since(mark)[-300:])
    if received and supported:
        check("listener report: the battlefield sound arrived", float(received.group(1)) > 2.5 and int(received.group(2)) > -70, received.group(0))

    # The same talker without the band: listeners say so (the talker's log has the reason)
    mark = log_size()
    host.run("command ext_remoteStartSpeaking:2,0,remote_net,1,radio1,1.000000,0,")
    check("listener log: radio without the battlefield sound says so",
          wait_log(r"Radio from client 2: battlefield sound not sent by the talker", 5, mark) is not None, log_since(mark)[-300:])
    host.run("command ext_remoteStopSpeaking:2,remote_net,")
    time.sleep(0.3)
    check("listener log: no level report for a transmission without the band",
          "Radio from client 2 ended" not in log_since(mark), log_since(mark)[-300:])

call("close")
host.close()


# ------------------------------------------------------------------------------------------- reasons it is not sent
def reason_for(codec, quality, listener_meta):
    h = Host(codec, quality, listener_meta)
    time.sleep(1.5)
    connect()
    m = log_size()
    set_gate("1,1,1,,")
    wait_log(r"capturing the sound of process", 5, m)
    time.sleep(1.0)
    m = log_size()
    send("startRadioSpeaking:radio1,")
    found = wait_log(r"Radio transmission: battlefield sound (on|not sent: .*)", 5, m)
    send("stopRadioSpeaking:")
    time.sleep(0.2)
    call("close")
    h.close()
    return found.group(1).strip() if found else "(no line)"


if supported:
    why = reason_for(OPUS_VOICE, 3, TRE_LISTENER)
    check("not sent on Opus Voice 3, and the log says so", why.startswith("not sent: channel codec 4 quality 3"), why)
    why = reason_for(OPUS_MUSIC, 10, OLD_TRE_LISTENER)
    check("not sent while a listener has TRE 1.0, and the log names it", why.startswith("not sent: client 2 has TRE 1.0.0.3"), why)
    why = reason_for(OPUS_MUSIC, 10, "-")
    check("a listener without TRE does not stop it", why == "on", why)
else:
    print("SKIP reason checks: this machine cannot capture process audio")

result = "all checks passed" if supported else "passed, the sound capture checks were SKIPPED"
print(f"\n{result if not failures else f'{len(failures)} check(s) failed'}")
sys.exit(1 if failures else 0 if supported else 77)  # 77: see SKIPPED in run_tests.py
