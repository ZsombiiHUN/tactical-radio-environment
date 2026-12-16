"""Malformed calls to the signal extension (tre_x64.dll / tre.dll, the "acre" target) must not crash the game.

Every call runs in a child process, so a crash shows up as that child's exit code instead of ending the test.

Usage: python -I test_signal_dll.py <path to the built acre.dll>
"""
import ctypes
import os
import subprocess
import sys
import tempfile
import threading
import time

# Commands as a mission (or a broken script) could send them through callExtension. The signal commands run on the
# extension's worker thread, so each child waits a moment before it exits.
CALLS = [
    ["load_map:"],
    ["load_map"],
    ["load_antenna:"],
    ["load_antenna:only_a_name"],
    ["signal_map:"],
    ["signal_map:id,10,0;0;0"],
    ["signal_map_get_sample_data:"],
    ["signal_map_get_sample_data:nothing,5,5,10,10"],
    ["signal_map_progress:"],
    ["process_signal:"],
    ["process_signal:0,id"],
    ["process_jamming:"],
    ["process_jamming:a,b,c"],
    ["peaks:"],
    [":"],
    [""],
    ["no_such_command:1,2,3"],
    ["version"],
]
ARGS_CALLS = [
    ("process_signal", []),
    ("process_signal", ["\"id\""]),
    ("process_jamming", []),
    ("process_jamming", ["[1,2]", "\"x\""]),
    ("load_antenna", ["\"a\""]),
]
WORKER_WAIT_S = 0.5


def child(dll_path, index):
    dll = ctypes.WinDLL(dll_path)
    dll.RVExtension.argtypes = [ctypes.c_char_p, ctypes.c_int, ctypes.c_char_p]
    dll.RVExtensionArgs.argtypes = [ctypes.c_char_p, ctypes.c_int, ctypes.c_char_p, ctypes.POINTER(ctypes.c_char_p), ctypes.c_int]
    dll.RVExtensionArgs.restype = ctypes.c_int
    callback_type = ctypes.CFUNCTYPE(ctypes.c_int, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_char_p)
    callbacks = []
    received = threading.Event()

    @callback_type
    def callback(name, function, data):
        callbacks.append((function, data))
        received.set()
        return 0
    dll.RVExtensionRegisterCallback.argtypes = [callback_type]
    dll.RVExtensionRegisterCallback(callback)
    out = ctypes.create_string_buffer(10240)
    start = time.perf_counter()
    dll.RVExtension(out, len(out), b"init:")
    if index == -1:
        elapsed_ms = (time.perf_counter() - start) * 1000
        # PreStart has no SQF callback handler. Neither repeated init nor
        # antenna loading should consume the first mission callback ID.
        dll.RVExtension(out, len(out), b"init:")
        dll.RVExtension(out, len(out), b"load_antenna:test,missing.aba,")
        accepted = out.value == b"1"
        dll.RVExtension(out, len(out), b"reset:")
        dll.RVExtension(out, len(out), b"process_signal:")
        # The failed antenna load is reported in the RPT through this threaded call, after the startup queue
        dll.RVExtension(out, len(out), b"antenna_status:")
        deadline = time.monotonic() + 10
        while len(callbacks) < 2 and time.monotonic() < deadline:
            received.wait(0.1)
        dll.RVExtension(out, len(out), b"stop:")
        print(f"result init {elapsed_ms:.2f} ms, accepted={accepted}, callbacks={callbacks!r}")
        expected = [(b"process_signal", b"[0,[[]]]"), (b"antenna_status", b'[1,[["test"]]]')]
        return 0 if accepted and callbacks == expected else 1
    if index < len(CALLS):
        for call in CALLS[index]:
            dll.RVExtension(out, len(out), call.encode())
    else:
        name, args = ARGS_CALLS[index - len(CALLS)]
        argv = (ctypes.c_char_p * max(len(args), 1))(*[a.encode() for a in args])
        dll.RVExtensionArgs(out, len(out), name.encode(), argv, len(args))
    time.sleep(WORKER_WAIT_S)
    print(f"result {out.value[:200]!r}")
    return 0


def main():
    if len(sys.argv) == 3:
        return child(sys.argv[1], int(sys.argv[2]))
    if len(sys.argv) != 2:
        print(__doc__)
        return 2
    print("== Signal extension: malformed calls")
    failures = 0
    dll_path = os.path.abspath(sys.argv[1])
    # The extension writes its logs into the working directory
    log_dir = tempfile.TemporaryDirectory(prefix="tre_signal_test_")
    for index, what in enumerate(["startup"] + CALLS + ARGS_CALLS, start=-1):
        try:
            proc = subprocess.run([sys.executable, "-I", os.path.abspath(__file__), dll_path, str(index)], capture_output=True, text=True,
                                  timeout=60, cwd=log_dir.name)
            ok = proc.returncode == 0
            results = [line for line in proc.stdout.splitlines() if line.startswith("result ")]
            detail = results[-1] if results else f"exit {proc.returncode & 0xFFFFFFFF:#x}"
        except subprocess.TimeoutExpired:
            ok = False
            detail = "hung"
        print(f"{'PASS' if ok else 'FAIL'} {what!r}  [{detail}]")
        failures += not ok
    log_dir.cleanup()
    total = 1 + len(CALLS) + len(ARGS_CALLS)
    print(f"{total - failures}/{total} passed")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
