"""Connection scenarios: what players do with TeamSpeak and Arma, and whether the game finds the plugin.

Reproduces the "TeamSpeak does not detect Arma" reports with the real DLLs of a TRE_TEST_BUILD build (pipe names end in
_tretest, so a real game and TeamSpeak can keep running): ts_host.exe --events plays TeamSpeak (plugin on/off, server
tabs connecting and disconnecting), and a separate process plays Arma with Arma2TS.dll, reconnecting every second and
pinging every 2 s like sys_io does. Each scenario prints what the game would log ("Pipe error: ...") and a verdict.

  python -I test_connect.py <build dir> [scenario names...] [--elevated] [--plugin <ACRE2TS.dll>] [--win32-plugin <ACRE2TS.dll>]

--elevated also runs the administrator scenarios for real: Windows asks once (UAC) to start an elevated helper.
Without it, "run as administrator" is approximated by integrity levels (the elevated side at medium, the other at low).
Exit code 1 if a scenario does not behave as expected.
"""
import ctypes
import ctypes.wintypes as wt
import glob
import os
import queue
import re
import shutil
import subprocess
import sys
import tempfile
import threading
import time

HERE = os.path.dirname(os.path.abspath(__file__))
THIS = os.path.abspath(__file__)
PIPES = [r"\\.\pipe\tre_comm_pipe_fromTS_tretest", r"\\.\pipe\tre_comm_pipe_toTS_tretest"]

failures = []


def check(name, ok, detail=""):
    print(f"  {'PASS' if ok else 'FAIL'} {name}{'' if not detail else '  [' + detail + ']'}")
    if not ok:
        failures.append(name)


def note(text):
    print(f"  .... {text}")


# ------------------------------------------------------------------ integrity levels (no administrator needed)
TOKEN_QUERY = 0x0008
TOKEN_ADJUST_DEFAULT = 0x0080
TokenIntegrityLevel = 25
TokenElevation = 20
SE_GROUP_INTEGRITY = 0x20


class SID_AND_ATTRIBUTES(ctypes.Structure):
    _fields_ = [("Sid", ctypes.c_void_p), ("Attributes", wt.DWORD)]


class TOKEN_MANDATORY_LABEL(ctypes.Structure):
    _fields_ = [("Label", SID_AND_ATTRIBUTES)]


advapi32 = ctypes.WinDLL("advapi32", use_last_error=True)
kernel32 = ctypes.WinDLL("kernel32", use_last_error=True)
user32 = ctypes.WinDLL("user32", use_last_error=True)
shell32 = ctypes.WinDLL("shell32", use_last_error=True)
kernel32.GetCurrentProcess.restype = wt.HANDLE
advapi32.OpenProcessToken.argtypes = [wt.HANDLE, wt.DWORD, ctypes.POINTER(wt.HANDLE)]
advapi32.SetTokenInformation.argtypes = [wt.HANDLE, ctypes.c_int, ctypes.c_void_p, wt.DWORD]
advapi32.GetTokenInformation.argtypes = [wt.HANDLE, ctypes.c_int, ctypes.c_void_p, wt.DWORD, ctypes.POINTER(wt.DWORD)]
advapi32.ConvertStringSidToSidW.argtypes = [wt.LPCWSTR, ctypes.POINTER(ctypes.c_void_p)]
advapi32.GetLengthSid.argtypes = [ctypes.c_void_p]
advapi32.GetSidSubAuthorityCount.argtypes = [ctypes.c_void_p]
advapi32.GetSidSubAuthorityCount.restype = ctypes.POINTER(ctypes.c_ubyte)
advapi32.GetSidSubAuthority.argtypes = [ctypes.c_void_p, wt.DWORD]
advapi32.GetSidSubAuthority.restype = ctypes.POINTER(wt.DWORD)


def own_token(access):
    token = wt.HANDLE()
    if not advapi32.OpenProcessToken(kernel32.GetCurrentProcess(), access, ctypes.byref(token)):
        raise ctypes.WinError(ctypes.get_last_error())
    return token


def integrity_level():
    """'low', 'medium', 'high' or 'system' (+ ' elevated' when the token is elevated)."""
    token = own_token(TOKEN_QUERY)
    size = wt.DWORD()
    advapi32.GetTokenInformation(token, TokenIntegrityLevel, None, 0, ctypes.byref(size))
    buf = ctypes.create_string_buffer(size.value)
    advapi32.GetTokenInformation(token, TokenIntegrityLevel, buf, size, ctypes.byref(size))
    sid = ctypes.cast(buf, ctypes.POINTER(TOKEN_MANDATORY_LABEL)).contents.Label.Sid
    rid = advapi32.GetSidSubAuthority(sid, advapi32.GetSidSubAuthorityCount(sid)[0] - 1)[0]
    elevation = wt.DWORD()
    advapi32.GetTokenInformation(token, TokenElevation, ctypes.byref(elevation), 4, ctypes.byref(size))
    kernel32.CloseHandle(token)
    name = {0x1000: "low", 0x2000: "medium", 0x2100: "medium+", 0x3000: "high", 0x4000: "system"}.get(rid, hex(rid))
    return name + (" elevated" if elevation.value else "")


def lower_own_integrity():
    """A process may lower (never raise) its own integrity level; children inherit it."""
    sid = ctypes.c_void_p()
    if not advapi32.ConvertStringSidToSidW("S-1-16-4096", ctypes.byref(sid)):
        raise ctypes.WinError(ctypes.get_last_error())
    label = TOKEN_MANDATORY_LABEL(SID_AND_ATTRIBUTES(sid, SE_GROUP_INTEGRITY))
    token = own_token(TOKEN_ADJUST_DEFAULT | TOKEN_QUERY)
    size = ctypes.sizeof(label) + advapi32.GetLengthSid(sid)
    if not advapi32.SetTokenInformation(token, TokenIntegrityLevel, ctypes.byref(label), size):
        raise ctypes.WinError(ctypes.get_last_error())
    kernel32.CloseHandle(token)


def pipe_label(name):
    """Mandatory label of a pipe as SDDL, or the error that stopped us reading it."""
    LABEL_SECURITY_INFORMATION = 0x10
    SE_FILE_OBJECT = 1
    sacl_sd = ctypes.c_void_p()
    get = advapi32.GetNamedSecurityInfoW
    get.argtypes = [wt.LPCWSTR, ctypes.c_int, wt.DWORD, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_void_p,
                    ctypes.c_void_p, ctypes.POINTER(ctypes.c_void_p)]
    code = get(name, SE_FILE_OBJECT, LABEL_SECURITY_INFORMATION | 0x4, None, None, None, None, ctypes.byref(sacl_sd))
    if code != 0:
        return f"(unreadable, error {code})"
    text = wt.LPWSTR()
    advapi32.ConvertSecurityDescriptorToStringSecurityDescriptorW.argtypes = [
        ctypes.c_void_p, wt.DWORD, wt.DWORD, ctypes.POINTER(wt.LPWSTR), ctypes.c_void_p]
    advapi32.ConvertSecurityDescriptorToStringSecurityDescriptorW(sacl_sd, 1, LABEL_SECURITY_INFORMATION | 0x4,
                                                                  ctypes.byref(text), None)
    value = text.value or ""
    kernel32.LocalFree(sacl_sd)
    return value


# ------------------------------------------------------------------ child processes
class Proc:
    """A child with line-based stdin/stdout. Lines are kept with their arrival time."""

    def __init__(self, cmd, label, cwd=None, env=None):
        self.label = label
        self.lines = []
        self.lock = threading.Lock()
        self.p = subprocess.Popen(cmd, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                  text=True, cwd=cwd, env=env, bufsize=1, encoding="utf-8", errors="replace")
        self.t = threading.Thread(target=self._read, daemon=True)
        self.t.start()

    def _read(self):
        for line in self.p.stdout:
            with self.lock:
                self.lines.append((time.perf_counter(), line.rstrip("\n")))

    def send(self, text):
        try:
            self.p.stdin.write(text + "\n")
            self.p.stdin.flush()
        except (OSError, ValueError):
            pass

    def text(self):
        with self.lock:
            return [line for _, line in self.lines]

    def wait_for(self, pattern, timeout, start=0):
        """Index of the first line (from line number start) matching pattern, or None. Looks at least once."""
        end = time.perf_counter() + timeout
        while True:
            for i, line in enumerate(self.text()[start:], start):
                if re.search(pattern, line):
                    return i
            if time.perf_counter() >= end or (self.p.poll() is not None and not self.t.is_alive()):
                return None
            time.sleep(0.05)

    def do(self, command, timeout=15):
        """ts_host --events command; True when it answered done."""
        start = len(self.text())
        self.send(command)
        return self.wait_for(r"^done " + re.escape(command), timeout, start) is not None

    def stop(self, timeout=10):
        if self.p.poll() is None:
            self.send("quit")
            try:
                self.p.wait(timeout)
            except subprocess.TimeoutExpired:
                self.kill()
        self.t.join(2)

    def kill(self):
        if self.p.poll() is None:
            self.p.kill()
            self.p.wait(5)
        try:
            self.p.stdin.close()
        except (OSError, ValueError):
            pass


class Env:
    def __init__(self, build_dir):
        def find(name):
            hits = glob.glob(os.path.join(build_dir, "bin", "**", name), recursive=True)
            if not hits:
                sys.exit(f"{name} not found under {build_dir}\\bin - is this a TRE_TEST_BUILD build?")
            return max(hits, key=os.path.getmtime)
        self.build_dir = build_dir
        self.host = find("ts_host.exe")
        self.plugin = find("ACRE2TS.dll")
        self.arma = find("Arma2TS.dll")
        self.steam = find("ACRE2Steam.dll")
        self.win32_plugin = None
        # Low integrity processes may only write below LocalLow
        local_low = os.path.join(os.environ["USERPROFILE"], "AppData", "LocalLow")
        self.work = tempfile.mkdtemp(prefix="tre_connect_", dir=local_low if os.path.isdir(local_low) else None)
        subprocess.run(["icacls", self.work, "/setintegritylevel", "(OI)(CI)low"], capture_output=True)

    def config_dir(self, name):
        path = os.path.join(self.work, name)
        os.makedirs(path, exist_ok=True)
        return path

    def ts(self, name="ts", low=False, plugin=None, seconds=180):
        cmd = [self.host, plugin or self.plugin, str(seconds), self.config_dir(name), "--events"]
        if low:
            cmd = [sys.executable, "-I", THIS, "--lowered", "--"] + cmd
        proc = Proc(cmd, name)
        proc.wait_for(r"^(loaded|LoadLibrary failed|lowered failed)", 10)
        return proc

    def game(self, name="arma", low=False, seconds=60, connect_every=1.0, ping_every=2.0):
        cmd = [sys.executable, "-I", THIS, "--arma", self.arma, str(seconds), str(connect_every), str(ping_every)]
        if low:
            cmd = [sys.executable, "-I", THIS, "--lowered", "--"] + cmd
        proc = Proc(cmd, name)
        proc.wait_for(r"^ready", 10)
        return proc


def ts_connected(env, name="ts", low=False):
    """TeamSpeak with the plugin enabled and connected to a server."""
    ts = env.ts(name, low=low)
    ts.do("init")
    ts.do("current 1")
    ts.do("connect 1")
    return ts


def first_error(game):
    for line in game.text():
        m = re.match(r"^[\d.]+ connect (?!1$)(.*)", line)
        if m:
            return m.group(1)
    return "-"


def connected_at(game, start=0):
    return game.wait_for(r"^[\d.]+ connected", 0, start) is not None


def pong_after(game, start, timeout=6):
    return game.wait_for(r"^[\d.]+ pong", timeout, start) is not None


# ------------------------------------------------------------------ the game side (separate process)
def run_game(dll_path, seconds, connect_every, ping_every):
    """Arma's sys_io loop: connect every second until "1", ping every 2 s, on "disconnected" close and start over.
    stdin: "freeze <s>" (no pings, e.g. a long loading screen), "close", "quit"."""
    dll = ctypes.WinDLL(dll_path)
    callback_type = ctypes.CFUNCTYPE(ctypes.c_int, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_char_p)
    events = queue.Queue()
    t0 = time.perf_counter()

    def out(text):
        print(f"{time.perf_counter() - t0:.2f} {text}", flush=True)

    @callback_type
    def on_callback(name, function, data):
        events.put((function.decode(), data.decode(errors="replace")))
        return 50

    dll.RVExtensionRegisterCallback.argtypes = [callback_type]
    dll.RVExtensionRegisterCallback(on_callback)
    dll.RVExtensionArgs.restype = ctypes.c_int
    dll.RVExtensionArgs.argtypes = [ctypes.c_char_p, ctypes.c_int, ctypes.c_char_p,
                                    ctypes.POINTER(ctypes.c_char_p), ctypes.c_int]

    def call(function, args=()):
        buf = ctypes.create_string_buffer(4096)
        quoted = ['"' + a + '"' for a in args]
        argv = (ctypes.c_char_p * max(1, len(quoted)))(*[q.encode() for q in quoted])
        dll.RVExtensionArgs(buf, 4096, function.encode(), argv, len(quoted))
        return buf.value.decode(errors="replace")

    commands = queue.Queue()

    def read_stdin():
        for line in sys.stdin:
            commands.put(line.strip())
    threading.Thread(target=read_stdin, daemon=True).start()

    print(f"ready {integrity_level()}", flush=True)
    connected = False
    last_result = None
    next_connect = next_ping = 0.0
    frozen_until = 0.0
    end = time.perf_counter() + seconds
    while time.perf_counter() < end:
        now = time.perf_counter()
        try:
            command = commands.get_nowait()
            if command == "quit":
                break
            if command.startswith("freeze "):
                frozen_until = now + float(command.split()[1])
                out("frozen")
            if command == "close":
                call("close")
                connected = False
                out("closed")
        except queue.Empty:
            pass
        while not events.empty():
            function, data = events.get()
            if function == "msg" and data.startswith("pong"):
                out("pong")
            elif function == "disconnected":
                out(f"disconnected {data}")
                call("close")
                connected = False
                last_result = None
        if now < frozen_until:
            time.sleep(0.02)
            continue
        if not connected and now >= next_connect:
            result = call("connect")
            if result != last_result:
                out(f"connect {result}")
                last_result = result
            if result == "1":
                connected = True
                out("connected")
                next_ping = now
            next_connect = now + connect_every
        if connected and now >= next_ping:
            call("send", ["ping:"])
            next_ping = now + ping_every
        time.sleep(0.02)
    call("close")
    out("exit")


# ------------------------------------------------------------------ pop-ups (a blocking MessageBox in ts_host)
EnumWindowsProc = ctypes.WINFUNCTYPE(wt.BOOL, wt.HWND, wt.LPARAM)


def window_text(hwnd):
    buf = ctypes.create_unicode_buffer(2048)
    user32.GetWindowTextW(hwnd, buf, 2048)
    return buf.value


def find_popup(pid, timeout):
    """Text of a top-level window of process pid ("title: body"), and its handle."""
    end = time.perf_counter() + timeout
    while time.perf_counter() < end:
        found = []

        def each(hwnd, _):
            owner = wt.DWORD()
            user32.GetWindowThreadProcessId(hwnd, ctypes.byref(owner))
            if owner.value == pid and user32.IsWindowVisible(hwnd):
                found.append(hwnd)
            return True
        user32.EnumWindows(EnumWindowsProc(each), 0)
        for hwnd in found:
            parts = []

            def child(c, _):
                cls = ctypes.create_unicode_buffer(64)
                user32.GetClassNameW(c, cls, 64)
                if cls.value == "Static" and window_text(c):
                    parts.append(window_text(c))
                return True
            user32.EnumChildWindows(hwnd, EnumWindowsProc(child), 0)
            return f"{window_text(hwnd)}: {' '.join(parts)}", hwnd
        time.sleep(0.1)
    return None, None


def press(hwnd, button_id):
    user32.PostMessageW(hwnd, 0x0111, button_id, 0)  # WM_COMMAND


# ------------------------------------------------------------------ scenarios
def s_baseline(env):
    """TeamSpeak running, plugin on, connected to a server; then Arma starts."""
    ts = ts_connected(env)
    game = env.game()
    ok = game.wait_for(r"^[\d.]+ connected", 5) is not None
    check("game connects", ok, first_error(game))
    check("plugin answers pings", pong_after(game, 0))
    game.stop(); ts.stop()


def s_no_server(env):
    """TeamSpeak open with TRE enabled, but not connected to any TeamSpeak server (or only browsing bookmarks)."""
    ts = env.ts()
    ts.do("init")
    game = env.game()
    connected = game.wait_for(r"^[\d.]+ connected", 4) is not None
    check("game cannot connect while TeamSpeak is on no server (expected)", not connected, first_error(game))
    ts.do("current 1")
    ts.do("connect 1")
    ok = game.wait_for(r"^[\d.]+ connected", 4) is not None
    check("game connects by itself once TeamSpeak joins a server", ok)
    game.stop(); ts.stop()


def s_plugin_off(env):
    """TeamSpeak connected to a server but TRE not enabled in Tools > Options > Addons (or TS5/TS6, or no TS)."""
    ts = env.ts()
    ts.do("current 1")  # on a server; a disabled plugin gets no events
    game = env.game()
    connected = game.wait_for(r"^[\d.]+ connected", 4) is not None
    check("game cannot connect while the plugin is disabled (expected)", not connected, first_error(game))
    ts.do("init")
    ok = game.wait_for(r"^[\d.]+ connected", 4) is not None
    check("enabling the plugin while on a server connects the game", ok)
    game.stop(); ts.stop()


def s_no_teamspeak(env):
    """TeamSpeak not running at all (same for TeamSpeak 5/6, which cannot load TeamSpeak 3 plugins)."""
    game = env.game()
    time.sleep(3)
    check("game cannot connect without TeamSpeak (expected)", game.wait_for(r"^[\d.]+ connected", 0) is None,
          first_error(game))
    ts = ts_connected(env)
    check("game connects once TeamSpeak is started and on a server",
          game.wait_for(r"^[\d.]+ connected", 4) is not None)
    game.stop(); ts.stop()


def s_server_reconnect(env):
    """TeamSpeak loses its server (kick, timeout, server switch) during the mission and joins again."""
    ts = ts_connected(env)
    game = env.game()
    game.wait_for(r"^[\d.]+ connected", 5)
    mark = len(game.text())
    ts.do("disconnect 1")
    lost = game.wait_for(r"^[\d.]+ disconnected", 8, mark)
    check("game notices TeamSpeak leaving the server", lost is not None, " | ".join(game.text()[mark:])[:200])
    ts.do("connect 1")
    again = game.wait_for(r"^[\d.]+ connected", 6, mark)
    check("game reconnects when TeamSpeak is back on a server", again is not None)
    if again is not None:
        check("pings work after the reconnect", pong_after(game, again))
    game.stop(); ts.stop()


def s_second_tab_disconnects(env):
    """Two server tabs: playing on tab 1, a second tab (another server) disconnects or is closed."""
    ts = ts_connected(env)
    ts.do("connect 2")
    game = env.game()
    game.wait_for(r"^[\d.]+ connected", 5)
    mark = len(game.text())
    ts.do("disconnect 2")
    time.sleep(3)
    dropped = game.wait_for(r"^[\d.]+ disconnected", 0, mark) is not None
    ping_ok = pong_after(game, len(game.text()), 4)
    check("closing another server tab leaves the game connected", not dropped and ping_ok,
          " | ".join(game.text()[mark:])[:200])
    again = game.wait_for(r"^[\d.]+ connected", 6, mark)
    if dropped:
        note(f"after the drop the game {'reconnected' if again is not None else 'did NOT reconnect'} "
             "(tab 1 is still on its server)")
    game.stop(); ts.stop()


def s_failed_tab(env):
    """Playing on tab 1; another tab tries a server that is down or full (TeamSpeak reports it as a disconnect)."""
    ts = ts_connected(env)
    game = env.game()
    game.wait_for(r"^[\d.]+ connected", 5)
    mark = len(game.text())
    ts.do("disconnect 3")  # connecting -> disconnected, never established
    time.sleep(3)
    dropped = game.wait_for(r"^[\d.]+ disconnected", 0, mark) is not None
    check("a failed connection attempt in another tab leaves the game connected",
          not dropped and pong_after(game, len(game.text()), 4), " | ".join(game.text()[mark:])[:200])
    game.stop(); ts.stop()


def s_own_tab_closes(env):
    """Two tabs on servers: TRE runs on tab 1, the player has selected tab 2, then tab 1 disconnects."""
    ts = ts_connected(env)
    ts.do("connect 2")
    game = env.game()
    game.wait_for(r"^[\d.]+ connected", 5)
    ts.do("current 2")
    mark = len(game.text())
    ts.do("disconnect 1")
    again = game.wait_for(r"^[\d.]+ connected", 8, mark)
    check("game carries on with the selected tab that is still on a server", again is not None,
          " | ".join(game.text()[mark:])[:200])
    if again is not None:
        check("pings work after moving to the other tab", pong_after(game, again))
    game.stop(); ts.stop()


def served_tab(env, ts, game):
    """The tab TRE runs on, seen from outside: only losing that tab's server disconnects the game."""
    for tab in (1, 2):
        mark = len(game.text())
        ts.do(f"disconnect {tab}")
        if game.wait_for(r"^[\d.]+ disconnected", 4, mark) is not None:
            return tab
        ts.do(f"connect {tab}")
    return None


def s_select_before_game(env):
    """Already on a community server; the player joins the game's server in a new tab, then starts Arma."""
    ts = ts_connected(env)
    ts.do("current 2")  # selected first, on its server a moment later
    ts.do("connect 2")
    game = env.game()
    ok = game.wait_for(r"^[\d.]+ connected", 6) is not None
    check("game connects", ok and pong_after(game, 0), first_error(game))
    check("TRE runs on the tab selected before the game started", served_tab(env, ts, game) == 2)
    game.stop(); ts.stop()


def s_select_during_game(env):
    """Playing on tab 1, the player looks at tab 2. TRE stays, until told to move from the Plugins menu."""
    ts = ts_connected(env)
    ts.do("connect 2")
    game = env.game()
    game.wait_for(r"^[\d.]+ connected", 5)
    pong_after(game, 0)
    mark = len(game.text())
    ts.do("current 2")
    dropped = game.wait_for(r"^[\d.]+ disconnected", 3, mark) is not None
    check("looking at another tab leaves the game connected", not dropped and pong_after(game, len(game.text()), 4),
          " | ".join(game.text()[mark:])[:200])
    mark = len(game.text())
    ts.do("use 2")
    again = game.wait_for(r"^[\d.]+ connected", 8, mark)
    check("the menu item moves TRE and the game reconnects", again is not None and pong_after(game, again),
          " | ".join(game.text()[mark:])[:200])
    check("TRE runs on the tab chosen in the menu", served_tab(env, ts, game) == 2)
    game.stop(); ts.stop()


def s_select_after_drop(env):
    """The selected tab TRE runs on disconnects while tab 2 is on a server; the player then selects tab 2."""
    ts = ts_connected(env)
    ts.do("connect 2")
    game = env.game()
    game.wait_for(r"^[\d.]+ connected", 5)
    mark = len(game.text())
    ts.do("disconnect 1")
    lost = game.wait_for(r"^[\d.]+ disconnected", 8, mark)
    check("game notices TeamSpeak leaving the server", lost is not None)
    ts.do("current 2")
    again = game.wait_for(r"^[\d.]+ connected", 8, mark)
    check("selecting the other tab brings the game back", again is not None and pong_after(game, again),
          " | ".join(game.text()[mark:])[:200])
    game.stop(); ts.stop()


def s_second_tab_connects(env):
    """Playing, then a second server tab is opened and connects (e.g. joining a friend's server meanwhile)."""
    ts = ts_connected(env)
    game = env.game()
    game.wait_for(r"^[\d.]+ connected", 5)
    mark = len(game.text())
    ts.do("connect 2")
    time.sleep(3)
    dropped = game.wait_for(r"^[\d.]+ disconnected", 0, mark) is not None
    check("connecting a second tab leaves the game connected", not dropped and pong_after(game, len(game.text()), 4),
          " | ".join(game.text()[mark:])[:200])
    game.stop(); ts.stop()


def s_plugin_toggled(env):
    """The plugin is switched off and on again (or TeamSpeak reloads plugins) during the mission."""
    ts = ts_connected(env)
    game = env.game()
    game.wait_for(r"^[\d.]+ connected", 5)
    mark = len(game.text())
    ts.do("shutdown")
    lost = game.wait_for(r"^[\d.]+ disconnected", 8, mark)
    check("game notices the plugin going away", lost is not None)
    ts.do("init")
    again = game.wait_for(r"^[\d.]+ connected", 6, mark)
    check("game reconnects after the plugin is enabled again (TS still on its server)", again is not None,
          " | ".join(game.text()[mark:])[-200:])
    game.stop(); ts.stop()


def s_teamspeak_restart(env):
    """TeamSpeak is closed or crashes mid-mission and is started again."""
    ts = ts_connected(env)
    game = env.game()
    game.wait_for(r"^[\d.]+ connected", 5)
    mark = len(game.text())
    ts.kill()
    lost = game.wait_for(r"^[\d.]+ disconnected", 8, mark)
    check("game notices TeamSpeak crashing", lost is not None)
    ts = ts_connected(env)
    again = game.wait_for(r"^[\d.]+ connected", 8, mark)
    check("game reconnects to the restarted TeamSpeak", again is not None, " | ".join(game.text()[mark:])[-200:])
    game.stop(); ts.stop()


def s_game_restart(env):
    """Arma crashes or is restarted while TeamSpeak stays on the server."""
    ts = ts_connected(env)
    game = env.game("arma1")
    game.wait_for(r"^[\d.]+ connected", 5)
    game.kill()
    t = time.perf_counter()
    game = env.game("arma2", seconds=30)
    ok = game.wait_for(r"^[\d.]+ connected", 15) is not None
    check("restarted game connects again", ok, f"{time.perf_counter() - t:.1f} s, first error {first_error(game)}")
    if ok:
        note(f"took {time.perf_counter() - t:.1f} s after the restart")
    game.stop(); ts.stop()


def s_zombie_game(env):
    """A crashed Arma stays in the background (still in Task Manager) holding the connection; the player starts Arma again."""
    ts = ts_connected(env)
    zombie = env.game("zombie")
    zombie.wait_for(r"^[\d.]+ connected", 5)
    zombie.send("freeze 120")  # alive but silent, like a hung process
    game = env.game("arma2", seconds=30)
    ok = game.wait_for(r"^[\d.]+ connected", 12) is not None
    check("new game gets the connection while the old one hangs (plugin drops silent games after 5 s)", ok,
          first_error(game))
    zombie.kill(); game.stop(); ts.stop()


def s_two_games(env):
    """Two copies of Arma on one PC with one TeamSpeak (e.g. a second client for testing)."""
    ts = ts_connected(env)
    a = env.game("arma1")
    a.wait_for(r"^[\d.]+ connected", 5)
    b = env.game("arma2")
    time.sleep(4)
    b_ok = b.wait_for(r"^[\d.]+ connected", 0) is not None
    a_drop = a.wait_for(r"^[\d.]+ disconnected", 0) is not None
    check("second game is refused, first keeps working (expected: one game per TeamSpeak)",
          not b_ok and not a_drop, f"second game: {first_error(b)}")
    a.stop(); b.stop(); ts.stop()


def s_long_freeze(env):
    """The game stops pinging for longer than 5 s (long loading screen, debugger, alt-tab freeze)."""
    ts = ts_connected(env)
    game = env.game()
    game.wait_for(r"^[\d.]+ connected", 5)
    mark = len(game.text())
    game.send("freeze 8")
    time.sleep(8.5)
    again = game.wait_for(r"^[\d.]+ pong", 10, mark)
    check("game recovers after an 8 s freeze", again is not None, " | ".join(game.text()[mark:])[-240:])
    game.stop(); ts.stop()


def s_two_teamspeaks(env):
    """Two TeamSpeak 3 clients with TRE (a second TS3 instance, or TS3 started twice from different installs)."""
    ts = ts_connected(env, "ts1")
    second = env.ts("ts2")
    second.send("init")
    second.send("current 1")
    second.send("connect 1")
    text, hwnd = find_popup(second.p.pid, 10)
    check("second TeamSpeak shows the conflicting-pipe pop-up", text is not None, (text or "")[:160])
    if hwnd:
        press(hwnd, 2)  # Cancel: the plugin then ends that TeamSpeak
        second.p.wait(10)
        note(f"pressing Cancel closed the second TeamSpeak (exit code {second.p.returncode})")
    game = env.game()
    check("game still connects to the first TeamSpeak", game.wait_for(r"^[\d.]+ connected", 5) is not None)
    game.stop(); second.kill(); ts.stop()


def s_manpack_has_the_game(env):
    """TRE runs in Manpack already, then TeamSpeak starts: TeamSpeak may not be closed for it, and can take over."""
    kernel32.CreateNamedPipeW.restype = kernel32.CreateMutexW.restype = wt.HANDLE
    pipe = kernel32.CreateNamedPipeW(PIPES[0], 3, 4, 1, 64, 64, 0, None)
    mark = kernel32.CreateMutexW(None, False, "Local\\" + PIPES[0].rsplit("\\", 1)[1] + "_manpack")
    ts = env.ts()
    ts.send("init")
    ts.send("current 1")
    ts.send("connect 1")
    text, hwnd = find_popup(ts.p.pid, 10)
    check("TeamSpeak says that Manpack has the game", "already running in Manpack" in (text or ""), (text or "")[:160])
    if hwnd:
        press(hwnd, 2)  # Cancel
    ts.do("disconnect 1")
    check("Cancel leaves TeamSpeak running", ts.p.poll() is None)
    ts.send("connect 1")
    text, hwnd = find_popup(ts.p.pid, 10)
    check("it asks again at the next connection", "already running in Manpack" in (text or ""), (text or "")[:160])
    kernel32.CloseHandle(wt.HANDLE(mark))
    kernel32.CloseHandle(wt.HANDLE(pipe))
    if hwnd:
        press(hwnd, 4)  # Retry
    game = env.game()
    check("Retry works once Manpack is closed", game.wait_for(r"^[\d.]+ connected", 5) is not None, first_error(game))
    check("plugin answers pings", pong_after(game, 0))
    game.stop(); ts.stop()


def s_ts_high_game_low(env):
    """A sandboxed (low integrity) game against a normal TeamSpeak. NOT what 'TeamSpeak as administrator' does: an elevated
    TeamSpeak's pipe has no label, counts as medium and a normal game connects (see --elevated)."""
    ts = ts_connected(env)
    game = env.game(low=True)
    note(f"game side runs at: {game.text()[0][6:] if game.text() else '?'}")
    ok = game.wait_for(r"^[\d.]+ connected", 5) is not None
    check("sandboxed low integrity game is refused (expected, the pipe is for the user's normal processes)", not ok,
          first_error(game))
    note(f"pipe label: {pipe_label(PIPES[0]) or '(none = medium)'}")
    game.stop(); ts.stop()


def s_ts_low_game_high(env):
    """The game one integrity level above TeamSpeak (like Arma as administrator; the real case is in --elevated)."""
    ts = ts_connected(env, low=True)
    game = env.game()
    ok = game.wait_for(r"^[\d.]+ connected", 5) is not None
    check("game above TeamSpeak's integrity level connects", ok, first_error(game))
    note(f"pipe label: {pipe_label(PIPES[0]) or '(none = medium)'}")
    game.stop(); ts.stop()


def s_wrong_architecture(env):
    """Only the 32-bit plugin (tre_win32.dll) where 64-bit TeamSpeak needs tre_win64.dll (or the other way round)."""
    if not env.win32_plugin:
        note("skipped: pass --win32-plugin <Win32 ACRE2TS.dll>")
        return
    ts = env.ts(plugin=env.win32_plugin)
    loaded = ts.wait_for(r"^LoadLibrary failed", 3)
    check("64-bit TeamSpeak cannot load the 32-bit plugin (expected)", loaded is not None,
          ts.text()[loaded] if loaded is not None else " | ".join(ts.text()))
    ts.kill()


def s_installer_denied(env):
    """The auto-installer cannot write the TeamSpeak plugins folder (TS in Program Files, Arma not elevated)."""
    ts_dir = env.config_dir("ts3client_readonly")
    plugins = os.path.join(ts_dir, "plugins")
    os.makedirs(plugins, exist_ok=True)
    subprocess.run(["icacls", plugins, "/deny", f"{os.environ['USERNAME']}:(OI)(CI)(W,D,DC)"], capture_output=True)
    popups = os.path.join(env.work, "popups.txt")
    code = (
        "import ctypes,sys\n"
        "d=ctypes.WinDLL(sys.argv[1]);d.RVExtension.argtypes=[ctypes.c_char_p,ctypes.c_int,ctypes.c_char_p]\n"
        "b=ctypes.create_string_buffer(4096);d.RVExtension(b,4096,b'2VER1.0.0');print(b.value.decode())\n")
    plugin_dir = os.path.join(os.path.dirname(env.steam), "plugin")
    os.makedirs(plugin_dir, exist_ok=True)
    made = []
    for name in ("tre_win32.dll", "tre_win64.dll"):
        target = os.path.join(plugin_dir, name)
        if not os.path.exists(target):
            shutil.copy(env.plugin, target)
            made.append(target)
    run_env = dict(os.environ, TRE_TEST_TS_LOCATION=ts_dir, TRE_TEST_POPUP_LOG=popups)
    result = subprocess.run([sys.executable, "-I", "-c", code, env.steam], capture_output=True, text=True, env=run_env)
    text = open(popups, encoding="utf-8").read() if os.path.exists(popups) else ""
    check("installer reports the copy failure instead of failing silently", "error 5" in text,
          (result.stdout.strip() + " " + text.replace("\n", " "))[:220])
    subprocess.run(["icacls", plugins, "/remove:d", os.environ["USERNAME"]], capture_output=True)
    for target in made:
        os.remove(target)


SCENARIOS = [
    ("baseline", s_baseline),
    ("no_teamspeak", s_no_teamspeak),
    ("no_server", s_no_server),
    ("plugin_off", s_plugin_off),
    ("server_reconnect", s_server_reconnect),
    ("second_tab_connects", s_second_tab_connects),
    ("second_tab_disconnects", s_second_tab_disconnects),
    ("failed_tab", s_failed_tab),
    ("own_tab_closes", s_own_tab_closes),
    ("select_before_game", s_select_before_game),
    ("select_during_game", s_select_during_game),
    ("select_after_drop", s_select_after_drop),
    ("plugin_toggled", s_plugin_toggled),
    ("teamspeak_restart", s_teamspeak_restart),
    ("game_restart", s_game_restart),
    ("zombie_game", s_zombie_game),
    ("two_games", s_two_games),
    ("long_freeze", s_long_freeze),
    ("two_teamspeaks", s_two_teamspeaks),
    ("manpack_has_the_game", s_manpack_has_the_game),
    ("ts_high_game_low", s_ts_high_game_low),
    ("ts_low_game_high", s_ts_low_game_high),
    ("wrong_architecture", s_wrong_architecture),
    ("installer_denied", s_installer_denied),
]


# ------------------------------------------------------------------ real administrator rights (one UAC prompt)
def wait_file(path, timeout):
    end = time.perf_counter() + timeout
    while time.perf_counter() < end:
        if os.path.exists(path):
            return True
        time.sleep(0.1)
    return False


def elevated_side(build_dir, share):
    """Runs elevated. Phase 1: TeamSpeak elevated for the normal game. Phase 2: the game elevated against normal
    TeamSpeak. Phase 3: both elevated. Results go to files in share."""
    env = Env(build_dir)
    log = open(os.path.join(share, "elevated.txt"), "w", encoding="utf-8")
    log.write(f"helper: {integrity_level()}\n")
    try:
        ts = ts_connected(env, "ts_admin")
        log.write(f"phase1 pipe label: {pipe_label(PIPES[0])}\n")
        log.flush()
        open(os.path.join(share, "phase1.ready"), "w").close()
        wait_file(os.path.join(share, "phase1.done"), 60)
        ts.stop()

        open(os.path.join(share, "phase1.closed"), "w").close()
        wait_file(os.path.join(share, "phase2.go"), 60)
        game = env.game("arma_admin")
        ok = game.wait_for(r"^[\d.]+ connected", 6) is not None
        pong = ok and pong_after(game, 0)
        log.write(f"phase2 game elevated -> normal TS: connected={ok} pong={pong} first_error={first_error(game)}\n")
        game.stop()
        open(os.path.join(share, "phase2.done"), "w").close()

        wait_file(os.path.join(share, "phase3.go"), 60)
        ts = ts_connected(env, "ts_admin3")
        game = env.game("arma_admin3")
        ok = game.wait_for(r"^[\d.]+ connected", 6) is not None
        log.write(f"phase3 both elevated: connected={ok} first_error={first_error(game)}\n")
        game.stop(); ts.stop()
    except Exception:  # report instead of dying silently in a window nobody sees
        import traceback
        log.write("helper error: " + traceback.format_exc() + "\n")
    log.close()
    open(os.path.join(share, "finished"), "w").close()


def s_elevated(env):
    """Real 'Run as administrator' on either side (Windows asks once)."""
    # Outside the low integrity work folder: the elevated helper and this process both write here
    # (not mkdtemp: its folder is owner-only, and files the elevated helper writes are owned by Administrators)
    share = os.path.join(tempfile.gettempdir(), f"tre_connect_admin_{os.getpid()}")
    os.makedirs(share, exist_ok=True)
    note(f"exchange folder {share}")
    params = subprocess.list2cmdline(["-I", THIS, "--elevated-side", env.build_dir, share])
    shell32.ShellExecuteW.restype = ctypes.c_void_p
    rc = shell32.ShellExecuteW(None, "runas", sys.executable, params, None, 0)
    if rc is None or rc <= 32:
        check("elevated helper started (UAC accepted)", False, f"ShellExecute {rc}")
        return
    if not wait_file(os.path.join(share, "phase1.ready"), 90):
        check("elevated helper started (UAC accepted)", False, "no answer in 90 s")
        return
    game = env.game("arma_normal")
    ok = game.wait_for(r"^[\d.]+ connected", 6) is not None
    check("TeamSpeak as administrator, Arma normal: game connects", ok, first_error(game))
    game.stop()
    open(os.path.join(share, "phase1.done"), "w").close()
    wait_file(os.path.join(share, "phase1.closed"), 20)

    ts = ts_connected(env, "ts_normal")
    open(os.path.join(share, "phase2.go"), "w").close()
    wait_file(os.path.join(share, "phase2.done"), 40)
    ts.stop()
    open(os.path.join(share, "phase3.go"), "w").close()
    wait_file(os.path.join(share, "finished"), 60)
    text = open(os.path.join(share, "elevated.txt"), encoding="utf-8").read()
    for line in text.splitlines():
        note(line)
    check("Arma as administrator, TeamSpeak normal: game connects", "phase2 game elevated -> normal TS: connected=True" in text)
    check("both as administrator: game connects", "phase3 both elevated: connected=True" in text)


# ------------------------------------------------------------------ main
def main():
    args = sys.argv[1:]
    if args[:1] == ["--lowered"]:
        try:
            lower_own_integrity()
        except OSError as e:
            print(f"lowered failed {e}", flush=True)
            return 1
        return subprocess.call(args[2:])
    if args[:1] == ["--arma"]:
        run_game(args[1], float(args[2]), float(args[3]), float(args[4]))
        return 0
    if args[:1] == ["--elevated-side"]:
        elevated_side(args[1], args[2])
        return 0
    if not args:
        print(__doc__)
        return 2

    env = Env(os.path.abspath(args[0]))
    names = [a for a in args[1:] if not a.startswith("--")]
    if "--plugin" in args:  # e.g. an older plugin build, to compare
        env.plugin = os.path.abspath(args[args.index("--plugin") + 1])
        names = [n for n in names if os.path.abspath(n) != env.plugin]
    if "--win32-plugin" in args:
        env.win32_plugin = os.path.abspath(args[args.index("--win32-plugin") + 1])
        names = [n for n in names if os.path.abspath(n) != env.win32_plugin]
    chosen = [(n, f) for n, f in SCENARIOS if not names or n in names]
    if "--elevated" in args:
        chosen.append(("elevated", s_elevated))
    print(f"test harness at {integrity_level()}, work folder {env.work}")
    for name, func in chosen:
        print(f"\n== {name}: {func.__doc__.strip()}")
        try:
            func(env)
        except Exception as e:
            import traceback
            traceback.print_exc()
            check(f"{name} ran", False, repr(e))
    shutil.rmtree(env.work, ignore_errors=True)
    print(f"\n{len(failures)} failed" + (": " + ", ".join(failures) if failures else ""))
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
