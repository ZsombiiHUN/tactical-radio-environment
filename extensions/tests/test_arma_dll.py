"""Stress tests for the reworked tre_arma extension against a fake TeamSpeak pipe server.

Usage: python -I test_arma_dll.py <path to test dll from a TRE_TEST_BUILD build (Arma2TS.dll)>
"""
import ctypes
import sys
import threading
import time
from ctypes import wintypes

DLL_PATH = sys.argv[1]
FROM_TS = b"\\\\.\\pipe\\tre_comm_pipe_fromTS_tretest"  # server writes, game reads
TO_TS = b"\\\\.\\pipe\\tre_comm_pipe_toTS_tretest"      # game writes, server reads

k32 = ctypes.WinDLL("kernel32", use_last_error=True)
k32.CreateNamedPipeA.restype = wintypes.HANDLE
k32.CreateNamedPipeA.argtypes = [ctypes.c_char_p, wintypes.DWORD, wintypes.DWORD, wintypes.DWORD,
                                 wintypes.DWORD, wintypes.DWORD, wintypes.DWORD, ctypes.c_void_p]
k32.ConnectNamedPipe.argtypes = [wintypes.HANDLE, ctypes.c_void_p]
k32.ReadFile.argtypes = [wintypes.HANDLE, ctypes.c_void_p, wintypes.DWORD, ctypes.POINTER(wintypes.DWORD), ctypes.c_void_p]
k32.WriteFile.argtypes = [wintypes.HANDLE, ctypes.c_void_p, wintypes.DWORD, ctypes.POINTER(wintypes.DWORD), ctypes.c_void_p]
k32.DisconnectNamedPipe.argtypes = [wintypes.HANDLE]
k32.CloseHandle.argtypes = [wintypes.HANDLE]
k32.CancelIoEx.argtypes = [wintypes.HANDLE, ctypes.c_void_p]
INVALID = ctypes.c_void_p(-1).value
ERROR_MORE_DATA = 234


class FakeTS:
    """Server end of both pipes, like the TeamSpeak plugin."""

    def __init__(self):
        mode = 4 | 2  # PIPE_TYPE_MESSAGE | PIPE_READMODE_MESSAGE, blocking
        self.write_pipe = k32.CreateNamedPipeA(FROM_TS, 3, mode, 1, 65536, 65536, 0, None)
        self.read_pipe = k32.CreateNamedPipeA(TO_TS, 3, mode, 1, 65536, 65536, 0, None)
        assert self.write_pipe != INVALID and self.read_pipe != INVALID, ctypes.get_last_error()
        self.received = []
        self.reading = threading.Event()
        self.reading.set()
        self.closed = False
        self.threads = [threading.Thread(target=self._connect, args=(p,), daemon=True)
                        for p in (self.write_pipe, self.read_pipe)]
        for t in self.threads:
            t.start()

    def _connect(self, pipe):
        k32.ConnectNamedPipe(pipe, None)

    def wait_connected(self):
        for t in self.threads:
            t.join(5)
        self.reader = threading.Thread(target=self._read_loop, daemon=True)
        self.reader.start()

    def _read_loop(self):
        buf = ctypes.create_string_buffer(512)  # small on purpose, exercises ERROR_MORE_DATA on our side too
        while not self.closed:
            self.reading.wait()
            parts = []
            while True:
                n = wintypes.DWORD(0)
                ok = k32.ReadFile(self.read_pipe, buf, len(buf), ctypes.byref(n), None)
                parts.append(buf.raw[:n.value])
                if ok:
                    break
                if ctypes.get_last_error() != ERROR_MORE_DATA:
                    return
            self.received.append(b"".join(parts).decode())

    def write(self, text, nul=True):
        data = text.encode() + (b"\0" if nul else b"")
        n = wintypes.DWORD(0)
        ok = k32.WriteFile(self.write_pipe, data, len(data), ctypes.byref(n), None)
        assert ok and n.value == len(data), ctypes.get_last_error()

    def close(self):
        self.closed = True
        k32.CancelIoEx(self.read_pipe, None)  # unblock our own reader thread first
        for p in (self.write_pipe, self.read_pipe):
            k32.DisconnectNamedPipe(p)
            k32.CloseHandle(p)


dll = ctypes.WinDLL(DLL_PATH)
CALLBACK = ctypes.CFUNCTYPE(ctypes.c_int, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_char_p)
callbacks = []
callback_lock = threading.Lock()
reject_every = [0]  # simulate a full callback buffer every N calls (0 = never)
callback_calls = [0]


@CALLBACK
def on_callback(name, function, data):
    with callback_lock:
        callback_calls[0] += 1
        if reject_every[0] and callback_calls[0] % reject_every[0] == 0:
            return -1
        callbacks.append((name.decode(), function.decode(), data.decode()))
    return 50


dll.RVExtensionRegisterCallback.argtypes = [CALLBACK]
dll.RVExtensionRegisterCallback(on_callback)
dll.RVExtensionArgs.restype = ctypes.c_int
dll.RVExtensionArgs.argtypes = [ctypes.c_char_p, ctypes.c_int, ctypes.c_char_p,
                                ctypes.POINTER(ctypes.c_char_p), ctypes.c_int]
dll.RVExtension.argtypes = [ctypes.c_char_p, ctypes.c_int, ctypes.c_char_p]

OUT_SIZE = 20480


def call_args(function, args=()):
    out = ctypes.create_string_buffer(OUT_SIZE)
    # callExtension passes strings quoted with inner quotes doubled
    quoted = ['"' + a.replace('"', '""') + '"' for a in args]
    argv = (ctypes.c_char_p * max(1, len(quoted)))(*[q.encode() for q in quoted])
    code = dll.RVExtensionArgs(out, OUT_SIZE, function.encode(), argv, len(quoted))
    return out.value.decode(), code


def call_legacy(function):
    out = ctypes.create_string_buffer(OUT_SIZE)
    dll.RVExtension(out, OUT_SIZE, function.encode())
    return out.value.decode()


def wait_for(predicate, timeout=10.0):
    end = time.time() + timeout
    while time.time() < end:
        if predicate():
            return True
        time.sleep(0.005)
    return predicate()


results = []


def check(name, condition, detail=""):
    results.append((name, bool(condition)))
    print(("PASS " if condition else "FAIL ") + name + (f"  [{detail}]" if detail else ""))


# 1. No server running
res, code = call_args("connect")
check("connect without server fails with error text", code == 1 and "CreateFileA" in res, res)

# 2. Connect
ts = FakeTS()
res, code = call_args("connect")
ts.wait_connected()
check("connect with server", (res, code) == ("1", 0), f"{res} {code}")

# 3. Game -> TS ordering and throughput, plus quoting
N = 20000
msgs = [f"updateSpeakingData:d,{i},0,0.5,1,2,3,0,1,0," for i in range(N)]
msgs[5] = 'setSetting:name,"quoted ""value""",'
start = time.perf_counter()
worst = 0.0
full_hits = 0
i = 0
while i < N:
    t0 = time.perf_counter()
    res, code = call_args("send", msgs[i:i + 100])
    worst = max(worst, time.perf_counter() - t0)
    assert code in (0, -2), (res, code)
    if code == -2:
        full_hits += 1
        time.sleep(0.001)
    i += int(res)  # only the accepted prefix was queued; resend the rest
call_time = time.perf_counter() - start
wait_for(lambda: len(ts.received) >= N, 20)
expected = msgs[:]
expected[5] = 'setSetting:name,"quoted ""value""",'
check("game->TS: all messages arrive in order", ts.received == expected, f"{len(ts.received)}/{N}")
check("game->TS: send never blocks the caller", worst < 0.05, f"worst batch call {worst * 1000:.2f} ms, total {call_time * 1000:.1f} ms, queue-full backoffs {full_hits}")

# 4. TS -> game via callback, including messages larger than the old 4 KiB/10 KiB limits
callbacks.clear()
big = "handleGetClientID:" + ("x" * 50000) + ","
for i in range(3000):
    ts.write(f"remoteStartSpeaking:{i},0,name,0,")
ts.write(big)
ts.write("pong:", nul=False)
wait_for(lambda: len(callbacks) >= 3002)
data = [c[2] for c in callbacks]
check("TS->game: callback delivers all messages in order",
      data[:3000] == [f"remoteStartSpeaking:{i},0,name,0," for i in range(3000)], f"{len(data)}")
check("TS->game: 50 KB message delivered intact", len(data) > 3000 and data[3000] == big)
check("TS->game: message without NUL terminator", len(data) > 3001 and data[3001] == "pong:")
check("TS->game: callback name/function", all(c[0] == "tre_arma" and c[1] == "msg" for c in callbacks))

# 5. Full callback buffer: retries keep every message and the order
callbacks.clear()
reject_every[0] = 3
for i in range(500):
    ts.write(f"m:{i},")
wait_for(lambda: len(callbacks) >= 500)
reject_every[0] = 0
check("TS->game: retries when the callback buffer is full", [c[2] for c in callbacks] == [f"m:{i}," for i in range(500)],
      f"{len(callbacks)}")

# 6. Stalled TeamSpeak: game thread must not block, queue is bounded
ts.reading.clear()
time.sleep(0.2)  # let the reader thread park
before = len(ts.received)
worst = 0.0
codes = set()
for i in range(0, 12000, 100):
    t0 = time.perf_counter()
    res, code = call_args("send", [f"stall:{j}," for j in range(i, i + 100)])
    worst = max(worst, time.perf_counter() - t0)
    codes.add(code)
status, _ = call_args("status")
check("stalled TS: send calls stay non-blocking", worst < 0.05, f"worst {worst * 1000:.2f} ms")
check("stalled TS: queue full reported (-2) instead of blocking", -2 in codes, f"codes {codes} status {status}")
ts.reading.set()
wait_for(lambda: len(ts.received) - before >= 4096, 20)
stalled = ts.received[before:]
check("stalled TS: queued messages delivered in order after recovery",
      stalled == sorted(stalled, key=lambda s: int(s.split(":")[1].rstrip(","))) and len(stalled) >= 4096, f"{len(stalled)}")

# 7. TeamSpeak goes away: disconnect reported through callback, sends refused
callbacks.clear()
ts.close()
wait_for(lambda: any(c[1] == "disconnected" for c in callbacks), 5)
check("TS closes: 'disconnected' callback", any(c[1] == "disconnected" for c in callbacks), str(callbacks[-1:]))
res, code = call_args("send", ["ping:"])
check("TS closes: send refused afterwards", code == -1, f"{code}")
status, _ = call_args("status")
check("TS closes: status shows disconnected", status.startswith("[false"), status)

# 8. Reconnect after close
call_args("close")
ts = FakeTS()
res, code = call_args("connect")
ts.wait_connected()
call_args("send", ["ping:"])
wait_for(lambda: ts.received == ["ping:"])
check("reconnect works", (res, code) == ("1", 0) and ts.received == ["ping:"], f"{res} {ts.received}")
# A full callback queue during disconnect must not hold up an explicit close.
reject_every[0] = 1
before = callback_calls[0]
ts.close()
wait_for(lambda: callback_calls[0] > before)
start = time.perf_counter()
call_args("close")
elapsed = time.perf_counter() - start
reject_every[0] = 0
check("close interrupts disconnect retries", callback_calls[0] > before and elapsed < .25, f"{elapsed:.3f}s")

# 9. Legacy interface (old scripts): connect, write, poll read, error codes
ts = FakeTS()
res = call_legacy("0ts")
ts.wait_connected()
check("legacy: connect", res == "1", res)
check("legacy: write", call_legacy("2ping:") == "1")
wait_for(lambda: ts.received == ["ping:"])
check("legacy: written message arrives", ts.received == ["ping:"], str(ts.received))
ts.write("pong:")
ts.write("y" * 15000)
got = []
wait_for(lambda: got.append(call_legacy("3")) or [g for g in got if g != "_JERR_NULL"] == ["pong:", "y" * 15000])
check("legacy: poll read incl. message > 10 KiB", [g for g in got if g != "_JERR_NULL"] == ["pong:", "y" * 15000])
check("legacy: empty read returns _JERR_NULL", call_legacy("3") == "_JERR_NULL")
ts.close()
wait_for(lambda: call_legacy("3") == "_JERR_FALSE", 5)
check("legacy: broken pipe reported once as _JERR_FALSE, then _JERR_NOCONNECT", call_legacy("3") == "_JERR_NOCONNECT")
call_legacy("1")

failed = [n for n, ok in results if not ok]
print(f"\n{len(results) - len(failed)}/{len(results)} passed")
sys.exit(1 if failed else 0)
