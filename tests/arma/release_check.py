"""The in-game test as a release step: builds the checked out commit, runs run_regression.py on it and remembers the result.

Usage: python release_check.py <x64 test build of the extensions>   (from a Visual Studio x64 command prompt, about 7 min)
       python release_check.py --verify [commit]                    (for release scripts: exit code 0 only if it passed)

The extension build must come from this checkout: cmake -S extensions -B <folder> -DTRE_TEST_BUILD=ON -DUSE_64BIT_BUILD=ON.
The result is kept in the .git folder, shared by all worktrees. Any later commit needs a new run.
"""
import glob
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
RECORD = "tre-release-check.json"
DLLS = {"acre.dll": "tre_x64.dll", "Arma2TS.dll": "tre_arma_x64.dll", "ACRE2TS.dll": os.path.join("plugin", "tre_win64.dll")}  # built: in the mod


def git(*args):
    return subprocess.run(["git", *args], cwd=ROOT, check=True, capture_output=True, text=True).stdout.strip()


def record_path():
    return os.path.join(os.path.abspath(os.path.join(ROOT, git("rev-parse", "--git-common-dir"))), RECORD)


def load():
    try:
        with open(record_path(), encoding="utf-8") as file:
            return json.load(file)
    except FileNotFoundError:
        return {}


def changes():
    return git("status", "--porcelain")


def verify(commit):
    commit = git("rev-parse", commit + "^{commit}")
    result = load().get(commit)
    if not result:
        print(f"{commit[:8]} has no in-game test result: run release_check.py on it")
        return 1
    print(f"{commit[:8]}: {result['passed']} passed, {result['failed']} failed on {result['date']}")
    return 0 if result["ok"] else 1


def find(build, name):
    found = [os.path.join(folder, name) for folder, _, files in os.walk(os.path.join(build, "bin")) if name in files]
    if len(found) != 1:
        sys.exit(f"{len(found)} files called {name} in {build}, expected one")
    return found[0]


def check(build):
    if changes():
        sys.exit("There are uncommitted changes or new files. The result would not belong to a commit.")
    commit = git("rev-parse", "HEAD")
    with open(os.path.join(build, "CMakeCache.txt"), encoding="utf-8") as file:
        cache = dict(re.findall(r"^(\w+):\w+=(.*)$", file.read(), re.M))
    if os.path.normcase(os.path.abspath(cache["CMAKE_HOME_DIRECTORY"])) != os.path.normcase(os.path.join(ROOT, "extensions")):
        sys.exit(f"The extension build is of another checkout: {cache['CMAKE_HOME_DIRECTORY']}")
    if cache.get("TRE_TEST_BUILD") != "ON" or cache.get("USE_64BIT_BUILD") != "ON":
        sys.exit("The extension build is not an x64 test build (TRE_TEST_BUILD and USE_64BIT_BUILD must be ON)")
    subprocess.run(["cmake", "--build", build, "--config", "RelWithDebInfo", "--target", "acre", "Arma2TS", "ACRE2TS", "ts_host"], check=True)
    subprocess.run(["hemtt", "build", "--no-bin"], cwd=ROOT, check=True)

    work = tempfile.mkdtemp(prefix="tre_release_check_")
    try:
        mod = os.path.join(work, "@tre")
        shutil.copytree(os.path.join(ROOT, ".hemttout", "build"), mod)
        # Left over from a release build of the extensions: would install the test plugin into the real TeamSpeak
        for installer in glob.glob(os.path.join(mod, "tre_steam*.dll")):
            os.remove(installer)
        os.makedirs(os.path.join(mod, "plugin"), exist_ok=True)
        for built, name in DLLS.items():
            shutil.copy(find(build, built), os.path.join(mod, name))
        run = subprocess.run([sys.executable, os.path.join(HERE, "run_regression.py"), mod, os.path.join(mod, "plugin", "tre_win64.dll"),
                              find(build, "ts_host.exe")], stdout=subprocess.PIPE, text=True, encoding="utf-8", errors="replace")
    finally:
        shutil.rmtree(work, ignore_errors=True)
    print(run.stdout)
    summary = re.search(r"^(\d+) passed, (\d+) failed", run.stdout, re.M)
    passed, failed = map(int, summary.groups()) if summary else (0, 1)
    if git("rev-parse", "HEAD") != commit or changes():
        sys.exit("The checkout changed during the test, the result is not kept")
    records = load()
    records[commit] = {"ok": run.returncode == 0 and passed > 0 and failed == 0, "passed": passed, "failed": failed,
                       "date": time.strftime("%Y-%m-%d %H:%M")}
    with open(record_path(), "w", encoding="utf-8") as file:
        json.dump(records, file, indent=1)
    return verify(commit)


if __name__ == "__main__":
    if len(sys.argv) in (2, 3) and sys.argv[1] == "--verify":
        sys.exit(verify(sys.argv[2] if len(sys.argv) == 3 else "HEAD"))
    if len(sys.argv) != 2 or sys.argv[1].startswith("-"):
        sys.exit(__doc__)
    sys.exit(check(os.path.abspath(sys.argv[1])))
