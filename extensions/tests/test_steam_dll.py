#!/usr/bin/env python3
"""Tests the TeamSpeak plugin installer (tre_steam) of a TRE_TEST_BUILD build.

  python -I test_steam_dll.py <ACRE2Steam.dll>

The test build never reads the registry or the real AppData: it installs only into the folder
in TRE_TEST_TS_LOCATION and writes its pop-ups to TRE_TEST_POPUP_LOG instead of showing them.
All folders use non-ASCII names, like a Windows user called "Gergő".
"""
import ctypes
import os
import shutil
import subprocess
import sys
import tempfile

FAILURES = []


def check(name, condition, detail=""):
    print(f"  {'ok  ' if condition else 'FAIL'} {name}" + (f"  ({detail})" if detail and not condition else ""))
    if not condition:
        FAILURES.append(name)


class Installer:
    def __init__(self, dll_path):
        self.dll = ctypes.WinDLL(dll_path)
        self.dll.RVExtension.argtypes = [ctypes.c_char_p, ctypes.c_int, ctypes.c_char_p]
        self.dll.RVExtension.restype = None

    def call(self, function):
        output = ctypes.create_string_buffer(10240)
        self.dll.RVExtension(output, len(output), function.encode("utf-8"))
        return output.value.decode("utf-8")


def read_popups(log):
    if not os.path.exists(log):
        return ""
    with open(log, encoding="utf-8") as file:
        text = file.read()
    os.remove(log)
    return text


def same_file(a, b):
    with open(a, "rb") as fa, open(b, "rb") as fb:
        return fa.read() == fb.read()


def main():
    if len(sys.argv) != 2:
        print(__doc__)
        return 2
    source_dll = os.path.abspath(sys.argv[1])

    with tempfile.TemporaryDirectory(prefix="tre_steam_") as root:
        mod = os.path.join(root, "Mods Gergő", "@tré")
        os.makedirs(os.path.join(mod, "plugin"))
        dll = os.path.join(mod, "tre_steam_x64.dll")
        shutil.copy(source_dll, dll)
        plugin_x64 = os.path.join(mod, "plugin", "tre_win64.dll")
        with open(plugin_x64, "wb") as file:
            file.write(b"plugin 64 v1")

        ts = os.path.join(root, "Users", "Gergő", "AppData", "Roaming", "TS3Client")
        os.makedirs(os.path.join(ts, "plugins"))
        popup_log = os.path.join(root, "popups.txt")
        os.environ["TRE_TEST_TS_LOCATION"] = ts
        os.environ["TRE_TEST_POPUP_LOG"] = popup_log

        installer = Installer(dll)
        target_x86 = os.path.join(ts, "plugins", "tre_win32.dll")
        target_x64 = os.path.join(ts, "plugins", "tre_win64.dll")

        def put_old_x86():  # TRE up to 1.2.0 installed a 32-bit plugin as well
            with open(target_x86, "wb") as file:
                file.write(b"plugin 32 v1")

        print("== Plugin installer")
        put_old_x86()
        check("check command answers 1", installer.call("0") == "1")

        result = installer.call("2VER0.1.0.1")
        popups = read_popups(popup_log)
        check("first start installs the plugin", result.startswith("[1,") and "Gergő" in result, result)
        check("plugin files copied into the accented user folder",
              os.path.exists(target_x64) and same_file(target_x64, plugin_x64))
        check("the old 32-bit plugin is removed and the pop-up says so", not os.path.exists(target_x86) and "tre_win32.dll" in popups, popups)
        check("success pop-up names version and folder",
              "TRE Installation Success" in popups and "(0.1.0.1)" in popups and ts in popups, popups)

        result = installer.call("2VER0.1.0.1")
        popups = read_popups(popup_log)
        check("second start: already installed, no pop-up", result == "[0]" and popups == "", result + popups)

        put_old_x86()
        result = installer.call("2VER0.1.0.1")
        popups = read_popups(popup_log)
        check("old 32-bit plugin next to an up-to-date 64-bit one is removed",
              not os.path.exists(target_x86) and same_file(target_x64, plugin_x64) and result == '[1,""]' and "tre_win32.dll" in popups, result + popups)
        check("and only once", installer.call("2VER0.1.0.1") == "[0]" and read_popups(popup_log) == "")

        with open(plugin_x64, "wb") as file:
            file.write(b"plugin 64 v2, a bit longer")
        put_old_x86()
        locked = ctypes.windll.kernel32.CreateFileW(target_x86, 0x80000000, 0, None, 3, 0, None)
        try:
            result = installer.call("2VER0.1.0.2")
            popups = read_popups(popup_log)
            check("new version is copied over the old one, also while the old 32-bit plugin is in use",
                  result.startswith("[1,") and same_file(target_x64, plugin_x64) and "tre_win32.dll" not in popups, result + popups)
        finally:
            ctypes.windll.kernel32.CloseHandle(ctypes.c_void_p(locked))
        installer.call("2VER0.1.0.2")
        read_popups(popup_log)
        check("the next start removes it", not os.path.exists(target_x86))

        with open(plugin_x64, "wb") as file:
            file.write(b"plugin 64 v3")
        locked = ctypes.windll.kernel32.CreateFileW(target_x64, 0x80000000, 0, None, 3, 0, None)
        try:
            result = installer.call("2VER0.1.0.3")
        finally:
            ctypes.windll.kernel32.CloseHandle(ctypes.c_void_p(locked))
        popups = read_popups(popup_log)
        check("plugin in use (TeamSpeak open) asks to close TeamSpeak",
              result == "[-4,true,32]" and "being in use" in popups, result + popups)

        os.environ["TRE_TEST_TS_LOCATION"] = os.path.join(root, "Users", "Gergő", "missing", "TS3Client")
        result = installer.call("2VER0.1.0.3")
        popups = read_popups(popup_log)
        check("missing TeamSpeak folder is reported, not skipped silently",
              result == "[-3,true]" and "unable to find a TeamSpeak 3 installation" in popups and mod in popups,
              result + popups)

        # A mod folder without the plugin ends the game, so this runs in its own process
        broken = os.path.join(root, "@broken")
        os.makedirs(broken)
        shutil.copy(source_dll, broken)
        subprocess.run([sys.executable, "-I", "-c",
                        "import ctypes, sys; ctypes.WinDLL(sys.argv[1]).RVExtension(ctypes.create_string_buffer(4096), 4096, b'2VER1')",
                        os.path.join(broken, os.path.basename(source_dll))], timeout=30)
        popups = read_popups(popup_log)
        check("a mod folder without the plugin names the missing file", "Missing file" in popups and "tre_win64.dll" in popups, popups)

        # Unload the DLL so the temporary folder can be deleted.
        kernel32 = ctypes.WinDLL("kernel32")
        kernel32.FreeLibrary.argtypes = [ctypes.c_void_p]
        kernel32.FreeLibrary(installer.dll._handle)
        del installer
    print()
    print("passed" if not FAILURES else f"FAILED: {', '.join(FAILURES)}")
    return 0 if not FAILURES else 1


if __name__ == "__main__":
    sys.exit(main())
