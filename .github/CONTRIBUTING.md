# Contributing to TRE

Bug reports, ideas and pull requests are all welcome. Questions and chat go to the [TRE Discord](https://discord.gg/PguBGY63du). Please read the [Code of Conduct](CODE_OF_CONDUCT.md).

## Reporting a bug

Before reporting, make sure TRE really is the cause: reproduce the bug with only `@CBA_A3` and `@tre` loaded (ACE3 optional) on a new, empty mission. Removing `@tre` from the mod list does not show that TRE is the cause. If the bug only happens together with a **third-party mod**, report it to that mod's author as well.

Then [open a bug report](https://github.com/ZsombiiHUN/tactical-radio-environment/issues/new/choose) and fill in the form. The RPT files, `<Arma 3 folder>\logs\tre_dll.log` and, for sound and radio bugs, `%LOCALAPPDATA%\Arma 3\tre_plugin.log` are usually what solves it. A short video helps too.

Security problems, such as a crash in a TRE DLL that another player can trigger, are reported privately: see [SECURITY.md](SECURITY.md).

## Suggesting a feature

Search the [open and closed issues](https://github.com/ZsombiiHUN/tactical-radio-environment/issues?q=is%3Aissue) first, including the `roadmap` label. If the idea is already there, comment or add a 👍 to that issue rather than opening a new one, also when it was turned down earlier and you have something new to add.

## Pull requests

1. Open an issue first for anything bigger than a small fix, so we can agree on the approach before you spend time on it.
2. Branch off `main`, with a name such as `fix/radio-background-level` or `feat/arsenal-radio-stats`.
3. Follow the [SQF](../docs/wiki/development/coding-guidelines-sqf.md) and [C++](../docs/wiki/development/coding-guidelines-cpp.md) guidelines and the style of the surrounding code.
4. Before you push, run `hemtt check` and the validators that CI runs (`python3 tools/config_style_checker.py`, `tools/stringtable_validator.py`, `tools/check_paths.py`). For extension changes, build and run the extension tests as described in the [README](../README.md#building-from-source).
5. Give the pull request a title like `System - What it does` and fill in the template, including where you tested it in game.

Every pull request must pass CI before it is merged. Pull requests are squash merged, so the title becomes the commit message on `main`.

## Releases

Releases are made by pushing a `vX.Y.Z` tag (or `vX.Y.Z-rc.N` for a pre-release). CI builds and signs the mod, attaches the zip to a GitHub release with the notes from `.github/release-notes/<tag>.md`, and publishes build provenance for the zip and the DLLs.

## License

By contributing you agree that your contribution is licensed under the [GNU GPL v3](../LICENSE), like the rest of TRE.
