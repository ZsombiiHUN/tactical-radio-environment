# Security policy

## Supported versions

Only the latest release gets security fixes: the [latest GitHub release](https://github.com/ZsombiiHUN/tactical-radio-environment/releases/latest) and the [Steam Workshop](https://steamcommunity.com/sharedfiles/filedetails/?id=3854366586) version. Pre-releases (`-rc` tags) are fixed by the next pre-release or release.

## What counts as a security problem

TRE runs native code on players' and servers' computers, so these are the most important:

- A crash, memory corruption or code execution in a TRE DLL (`tre*.dll` loaded by Arma 3, or the TeamSpeak plugin `plugin/tre_win64.dll`) that another player, a server, a mission or a TeamSpeak server can trigger.
- A way for a player to read or change other players' radio traffic, settings or files that TRE should not allow, for example through remote execution of TRE functions.
- A release file whose DLLs do not match the build provenance published for that release (see below).

Gameplay exploits that need Zeus, debug console or admin access already have that access and are ordinary bugs: report them in a [normal issue](https://github.com/ZsombiiHUN/tactical-radio-environment/issues/new/choose).

## Reporting a vulnerability

Please **do not open a public issue**. Report it privately through GitHub:

1. Go to the [Security tab](https://github.com/ZsombiiHUN/tactical-radio-environment/security) and press **Report a vulnerability** ([direct link](https://github.com/ZsombiiHUN/tactical-radio-environment/security/advisories/new)).
2. Include the TRE version, what an attacker needs (for example "a player on the same server"), steps or a mission to reproduce, and the logs (`<Arma 3 folder>\logs\tre_dll.log`, `%LOCALAPPDATA%\Arma 3\tre_plugin.log` and the RPT files).

You should get an answer within a week. Once a fix is released the advisory is published, with credit to you unless you ask not to be named.

If the problem is in code that TRE inherited unchanged from [ACRE2](https://github.com/IDI-Systems/acre2), it most likely affects ACRE2 too: please report it to the ACRE2 team as well.

## Checking that a release is genuine

TRE's DLLs are not whitelisted by BattlEye yet, so it matters that you run the files built from this repository. Releases made after 1.1.1-rc.1 carry [build provenance attestations](https://docs.github.com/actions/how-tos/secure-your-work/use-artifact-attestations/use-artifact-attestations) made by GitHub Actions. With the [GitHub CLI](https://cli.github.com/) you can check a downloaded zip or any DLL from it:

```
gh attestation verify tre-v1.2.0.zip -R ZsombiiHUN/tactical-radio-environment
gh attestation verify "@tre\tre_x64.dll" -R ZsombiiHUN/tactical-radio-environment
```

Use the name of the zip you downloaded. For a release made before attestations were added, `gh attestation verify` finds none; that is expected.

The PBOs are signed with the server key in `keys/` of the same release.
