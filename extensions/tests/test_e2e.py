"""End-to-end test: the game-side extension (Arma2TS.dll) talking to the TeamSpeak plugin (ACRE2TS.dll),
which is loaded by ts_host.exe, a stand-in for the TeamSpeak client. Both DLLs must come from a TRE_TEST_BUILD
build, so they use the _tretest pipe names and never meet a real game or TeamSpeak.

Usage: python -I test_e2e.py <Arma2TS.dll> <ACRE2TS.dll> <ts_host.exe> <config dir>
Exit code 1 if any check fails.
"""
import ctypes
import os
import re
import statistics
import subprocess
import sys
import threading
import time

ARMA_DLL, PLUGIN_DLL, HOST, CONFIG = sys.argv[1:5]
HOST_SECONDS = "25"

failures = []


def check(name, ok, detail=""):
    print(f"{'PASS' if ok else 'FAIL'} {name}{'' if ok or not detail else '  ' + detail}")
    if not ok:
        failures.append(name)


# The plugin's log (test build name, appended to): the radio background checks read what this run adds
# (its folder may not exist on a fresh machine without Arma, such as CI: then the plugin could not write the log)
PLUGIN_LOG = os.path.join(os.environ.get("LOCALAPPDATA", ""), "Arma 3", "tre_plugin_tretest.log")
os.makedirs(os.path.dirname(PLUGIN_LOG), exist_ok=True)
log_start = os.path.getsize(PLUGIN_LOG) if os.path.exists(PLUGIN_LOG) else 0


def plugin_log():
    try:
        with open(PLUGIN_LOG, "rb") as f:
            f.seek(log_start)
            return f.read().decode(errors="replace")
    except OSError:
        return ""


def wait_log(pattern, timeout, after=0, keep_alive=True):
    """Waits for a line in the plugin log. Pings the plugin meanwhile while connected: it drops a game that says
    nothing for PIPE_TIMEOUT (5 s)."""
    end = time.perf_counter() + timeout
    next_ping = 0.0
    while time.perf_counter() < end:
        text = plugin_log()[after:]
        if re.search(pattern, text):
            return True
        if keep_alive and time.perf_counter() >= next_ping:
            call("send", ["ping:"])
            next_ping = time.perf_counter() + 1.0
        time.sleep(0.05)
    return False


host = subprocess.Popen([HOST, PLUGIN_DLL, HOST_SECONDS, CONFIG], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
time.sleep(1.5)

dll = ctypes.WinDLL(ARMA_DLL)
CALLBACK = ctypes.CFUNCTYPE(ctypes.c_int, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_char_p)
lock = threading.Lock()
pongs = []  # arrival times
others = []


@CALLBACK
def on_callback(name, function, data):
    text = data.decode(errors="replace")
    with lock:
        if function == b"msg" and text.startswith("pong:"):
            pongs.append(time.perf_counter())
        else:
            others.append((name.decode(), function.decode(), text[:80]))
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


def send_all(messages):
    i = 0
    while i < len(messages):
        res, code = call("send", messages[i:i + 100])
        i += int(res or 0)
        if code == -2:
            time.sleep(0.001)
        elif code != 0:
            raise RuntimeError(f"send failed {code}")


def wait_pongs(n, timeout):
    end = time.perf_counter() + timeout
    while time.perf_counter() < end:
        with lock:
            if len(pongs) >= n:
                return True
        time.sleep(0.0005)
    return False


def connect(timeout=15):
    start = time.perf_counter()
    while True:
        res, code = call("connect")
        if code == 0 or time.perf_counter() - start > timeout:
            return code == 0, time.perf_counter() - start
        time.sleep(0.05)


ok, _ = connect()
check("connect to the plugin", ok)
time.sleep(0.5)

# 1. Round-trip latency, one ping at a time
latencies = []
for _ in range(100):
    with lock:
        base = len(pongs)
    t0 = time.perf_counter()
    send_all(["ping:"])
    if not wait_pongs(base + 1, 5):
        break
    with lock:
        latencies.append((pongs[base] - t0) * 1000)
check("100 pings answered", len(latencies) == 100, f"{len(latencies)} answered")
if latencies:
    print(f"     round trip: median {statistics.median(latencies):.2f} ms, max {max(latencies):.2f} ms")
    check("median round trip below 5 ms", statistics.median(latencies) < 5)

# 2. Throughput: bursts of pings stand in for bursts of speaking updates
for burst in (200, 2000):
    with lock:
        base = len(pongs)
    t0 = time.perf_counter()
    send_all(["ping:"] * burst)
    ok = wait_pongs(base + burst, 30)
    dt = time.perf_counter() - t0
    with lock:
        got = len(pongs) - base
    print(f"     burst {burst}: {got}/{burst} in {dt * 1000:.0f} ms ({got / dt:.0f} msg/s)")
    check(f"burst of {burst} messages answered", ok and got == burst)
    time.sleep(0.5)

# 3. A message larger than the plugin's read buffer, whose tail looks like another message, must arrive whole
with lock:
    base = len(pongs)
big = "unknownProcedure:" + "a" * (10239 - len("unknownProcedure:")) + "ping:,"
send_all([big])
time.sleep(1.0)
with lock:
    spurious = len(pongs) - base
check("oversized message is not split", spurious == 0, f"{spurious} spurious pong(s)")

# 4. Close and reconnect at once, as on a mission restart
call("close")
ok, took = connect()
with lock:
    base = len(pongs)
send_all(["ping:"])
check("reconnect after close", ok and wait_pongs(base + 1, 5), f"took {took * 1000:.0f} ms")

# 5. Repeated close/reconnect cycles; the session must also survive idle time
for cycle in range(5):
    time.sleep(0.3)
    with lock:
        base = len(pongs)
    send_all(["ping:"] * 50)
    batch_ok = wait_pongs(base + 50, 5)
    time.sleep(0.5)
    with lock:
        base = len(pongs)
    send_all(["ping:"])
    idle_ok = wait_pongs(base + 1, 5)
    check(f"reconnect cycle {cycle + 1}", batch_ok and idle_ok, f"batch {batch_ok}, after idle {idle_ok}")
    call("close")
    connect()

# 6. Receiver noise of a jammed radio (tre_sys_jamming_fnc_noisePFH): start, update, stop, a malformed one; the
#    plugin keeps answering
with lock:
    base = len(pongs)
send_all([
    "setRadioNoise:acre_prc152_id_1,0,0.8,-2,0,0,0,98,0,",
    "setRadioNoise:acre_prc152_id_1,0.2,0.8,-2,0,0,0,98,0,",
    "setRadioNoise:acre_prc77_id_1,0,0.5,1200.5,3400.2,12.5,1,5290,1,",
    "setRadioNoise:acre_prc152_id_1,-1,0,0,0,0,0,0,0,",
    "setRadioNoise:",
    "setRadioNoise:acre_prc77_id_1,-1,",
    "ping:",
])
check("receiver noise messages are handled", wait_pongs(base + 1, 5))

# 7. Radio background (setRadioBackground, GameAudioCapture): the plugin captures the sound of the process on the
#    other end of the pipe (here this Python process, which loaded Arma2TS.dll), stops when the game disconnects or
#    the setting goes off, and stopping while it starts is not reported as a failure
UNSUPPORTED = r"cannot capture the game's sound|activation failed|starting the capture failed"
pid = os.getpid()
mark = len(plugin_log())
send_all(["setRadioBackground:1,1,1.0,"])
started = wait_log(rf"capturing the sound of process {pid}\b", 5, mark)
check("radio background: capture starts for the game's process", started, f"pid {pid}")
wait_log(r"(?!)", 1.5)  # let it run a moment, connection kept alive
supported = not re.search(UNSUPPORTED, plugin_log()[mark:])
send_all(["setRadioBackground:0,0,0,"])
check("radio background: setting off stops the capture", wait_log(r"capture stopped", 5, mark))

mark = len(plugin_log())
send_all(["setRadioBackground:1,1,NaN,", "setRadioBackground:1,0,-5,", "setRadioBackground:", "ping:"])
with lock:
    base = len(pongs)
send_all(["ping:"])
check("radio background: odd values are handled", wait_pongs(base + 1, 5))
call("close")
check("radio background: game disconnect stops the capture", wait_log(r"capture stopped", 5, mark, keep_alive=False))

if supported:
    # Start and stop at once, again and again (mission restarts): cancelled, never "cannot capture"
    mark = len(plugin_log())
    for _ in range(5):
        connect()
        send_all(["setRadioBackground:1,1,1.0,"])
        call("close")
        time.sleep(0.05)
    wait_log(r"(?!)", 1.0, keep_alive=False)
    text = plugin_log()[mark:]
    check("radio background: stopping while starting is not reported as a failure", not re.search(UNSUPPORTED, text),
          text[-300:])
else:
    print("SKIP radio background cancel check: this machine cannot capture process audio")

with lock:
    check("no unexpected callbacks", not others, str(others[:5]))

# 8. Plugin shutdown while the radio background is capturing: the host must exit cleanly, capture stopped (the game
#    side is told that TeamSpeak went away, which is expected here)
ok, _ = connect()
mark = len(plugin_log())
send_all(["setRadioBackground:1,1,1.0,"])
wait_log(r"capturing the sound of process", 5, mark)
out, _ = host.communicate(timeout=90)
check("radio background: stopped at plugin shutdown", "capture stopped" in plugin_log()[mark:])
call("close")
with lock:
    unexpected = [o for o in others if o[1] != "disconnected"]
    check("no unexpected callbacks at shutdown", not unexpected, str(unexpected[:5]))
check("plugin host exited cleanly", host.returncode == 0, out[-500:])
shutdown = re.search(r"shutdown took (\d+) ms", out)
check("plugin shutdown is quick", shutdown is not None and int(shutdown.group(1)) < 5000, out[-300:])

result = "all checks passed" if supported else "passed, the radio background cancel check was SKIPPED"
print(f"\n{result if not failures else str(len(failures)) + ' check(s) failed'}")
sys.exit(1 if failures else 0 if supported else 77)  # 77: see SKIPPED in run_tests.py
