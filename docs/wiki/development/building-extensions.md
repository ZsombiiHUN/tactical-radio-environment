---
title: Building Extensions
---

How to build TRE's Arma 3 extensions and the TeamSpeak plugin.

## Requirements

- Visual Studio 2022 with the C++ desktop workload, which brings the Windows SDK and CMake
- [Python 3](https://www.python.org/) for the tests

The old DirectX SDK is not needed.

## Build

In the project root:

```
cmake -S extensions -B build -A x64
cmake --build build --config RelWithDebInfo
```

This puts the DLLs where the [mod build](building) expects them:

| DLL | What it is |
|---|---|
| `tre_x64.dll` | Arma extension: radio signals, terrain and antennas |
| `tre_arma_x64.dll` | Arma extension: connection to the TeamSpeak plugin |
| `tre_steam_x64.dll` | Arma extension: installs the plugin into TeamSpeak when the game starts |
| `plugin/tre_win64.dll` | TeamSpeak plugin: who is heard, and how |

## Test

Tests need their own build folder. A test build uses its own pipe names, so it can run next to a real game and TeamSpeak, and it leaves the DLLs in the build folder.

```
cmake -S extensions -B build-test -A x64 -DTRE_TEST_BUILD=ON
cmake --build build-test --config RelWithDebInfo --target <targets>
python -I extensions/tests/run_tests.py build-test
```

The targets are listed at the top of [`run_tests.py`](https://github.com/ZsombiiHUN/tactical-radio-environment/blob/main/extensions/tests/run_tests.py). Run one test at a time: they share the pipes. Checks that need something this PC does not have, such as a sound device, are reported as skipped.
