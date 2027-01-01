---
title: Branching and Release
---

## Versioning

TRE uses a versioning strategy based on [semver.org](http://semver.org): **`MAJOR.MINOR.PATCH.BUILD`**. We increment the:

```
MAJOR version when we switch to a new Arma version (i.e. Arma 4 or standalone expansion).
MINOR version when we add new features or large amount of bug fixes.
PATCH version when a release contains only bug fixes.
BUILD number for every release and release candidate, so that players with different builds are told.
```

The version is in two files, which have to be the same: `addons/main/script_version.hpp` and `extensions/src/ACRE2Shared/version.h`. `python tools/version_checker.py <tag>` checks them, and GitHub runs it for every pull request and release.

## In-game test before a release

Every release commit has to pass the in-game test. It needs Arma 3, the Arma 3 Server, CBA and ACE, so CI cannot run it. In a Visual Studio x64 command prompt, on the commit that will be released:

```
cmake -S extensions -B <folder> -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -DTRE_TEST_BUILD=ON -DUSE_64BIT_BUILD=ON
python tests/arma/release_check.py <folder>
```

It builds the commit, runs `tests/arma/run_regression.py` on it (all checks and the stress test with saved loadouts) and remembers the result. `python tests/arma/release_check.py --verify <commit>` ends with exit code 0 only if that exact commit has passed, so release scripts call it before they push anything.

## Branches

`main` is the only permanent branch. Every change is made on its own branch and merged into `main` with a pull request. Player-facing changes add a line to `.github/release-notes/unreleased.md`.

## Releasing

1. Raise the version in both files.
2. Move the notes from `unreleased.md` to `.github/release-notes/<tag>.md`.
3. Run the in-game test on that commit.
4. Push the tag, `v1.2.1` for a release or `v1.2.1-rc.1` for a release candidate. GitHub builds, signs and publishes it, and announces it on Discord.
