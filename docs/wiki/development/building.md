---
title: Building
---

How to build TRE and test changes to it. The addons are built with [HEMTT](https://hemtt.dev), the extensions and the TeamSpeak plugin with CMake and Visual Studio, see [Building Extensions](building-extensions).

## Requirements

- Arma 3, started once from Steam
- Arma 3 Tools (available on Steam), for builds with binarized files
- [HEMTT](https://github.com/BrettMayson/HEMTT/releases), in `PATH` or in the project root. `tools/setup.bat` downloads it into the project root. Releases are built with the version in [`ci.yml`](https://github.com/ZsombiiHUN/tactical-radio-environment/blob/main/.github/workflows/ci.yml) (`HEMTT_VERSION`).
- [CBA_A3](https://steamcommunity.com/workshop/filedetails/?id=450814997), and [ACE3](https://steamcommunity.com/sharedfiles/filedetails/?id=463939057) for the interaction menus
- [Python 3](https://www.python.org/) for the checks in `tools`

A P-drive is not needed.

## Getting the Source Code

```bat
git clone https://github.com/ZsombiiHUN/tactical-radio-environment.git
```

## DLLs

The mod needs `tre_x64.dll`, `tre_arma_x64.dll` and `plugin/tre_win64.dll`, and `tre_steam_x64.dll` to install the plugin into TeamSpeak. [Build them yourself](building-extensions), which puts them into the project root, or copy them from the [latest release](https://github.com/ZsombiiHUN/tactical-radio-environment/releases/latest).

{% include important.html content="With `tre_steam_x64.dll` in the mod, the game copies the mod's plugin into your TeamSpeak when it starts. Start Arma 3 with `-skipTrePluginCopy` if you do not want that." %}

## Builds

Run these in the project root:

| Command | Result | For |
|---|---|---|
| `hemtt check` | none | Errors and warnings in configs and scripts |
| `hemtt dev` | `.hemttout/dev` | Your own PC, with [file patching](#file-patching) |
| `hemtt launch` | `.hemttout/dev`, then starts the game with CBA and ACE3 | The same, in one step |
| `hemtt build` | `.hemttout/build` | Tests with others |
| `hemtt release` | `.hemttout/release`, signed, and an archive in `releases` | A signed mod. Releases of TRE itself are only built on GitHub, see [Branching and Release](branching-and-release) |

Load the folder as a local mod in the Arma 3 Launcher, or with `-mod=@CBA_A3;@ace;<path to the folder>`.

Before you open a pull request, run `hemtt check` and the checks that the `validate` job in [`ci.yml`](https://github.com/ZsombiiHUN/tactical-radio-environment/blob/main/.github/workflows/ci.yml) runs. How to test in the game is described in [`tests/shakedown`](https://github.com/ZsombiiHUN/tactical-radio-environment/blob/main/tests/shakedown/README.md) and [`tests/arma`](https://github.com/ZsombiiHUN/tactical-radio-environment/tree/main/tests/arma).

## File Patching

File patching lets you change scripts while the game is running: restart the mission to load them. `hemtt launch` sets it up. To start the game yourself, build with `hemtt dev`, add `-filePatching`, and link the folder once from a command prompt with administrator rights:

```bat
mklink /J "[Arma 3 installation folder]\z\tre" "[project folder]\.hemttout\dev"
```

Build again after you add a file, the game only finds files that are in the PBOs. Changes to configs need a restart of the game.

### Disable CBA Function Caching

CBA keeps a compiled version of functions, so changed files are not read again. There are three ways to turn that off:

- Load `cba_cache_disable.pbo` from CBA's `optionals` folder.
- Add this to the `description.ext` of your test mission:

```cpp
class CfgSettings {
    class CBA {
        class Caching {
            compile = 0;
            xeh = 0;
            functions = 0;
        };
    };
};
```

- For a single addon, which keeps mission restarts fast, add this line to its `script_component.hpp`:

```cpp
#define DISABLE_COMPILE_CACHE
```
