<p align="center">
    <img src="extras/workshop/v2/01_contact.jpg" width="640" alt="Tactical Radio Environment. Built on ACRE2: every radio, every mission, a whole new sound.">
</p>

<h1 align="center">TRE - Tactical Radio Environment</h1>

<p align="center">
    <strong>Realistic radio and voice for Arma 3, through TeamSpeak 3.</strong><br>
    A drop-in replacement for ACRE2.
</p>

<p align="center">
    <a href="https://github.com/ZsombiiHUN/tactical-radio-environment/releases/latest"><img src="https://img.shields.io/github/v/release/ZsombiiHUN/tactical-radio-environment?style=flat-square&label=Version&color=f2a900" alt="Latest version"></a>
    <a href="https://steamcommunity.com/sharedfiles/filedetails/?id=3854366586"><img src="https://img.shields.io/steam/subscriptions/3854366586?style=flat-square&logo=steam&label=Subscribers&color=1b2838" alt="Steam Workshop subscribers"></a>
    <a href="https://github.com/ZsombiiHUN/tactical-radio-environment/actions/workflows/ci.yml"><img src="https://img.shields.io/github/actions/workflow/status/ZsombiiHUN/tactical-radio-environment/ci.yml?branch=main&style=flat-square&label=CI" alt="CI status"></a>
    <a href="LICENSE"><img src="https://img.shields.io/badge/License-GPLv3-lightgrey?style=flat-square" alt="License: GPLv3"></a>
</p>

<p align="center">
    <a href="https://steamcommunity.com/sharedfiles/filedetails/?id=3854366586"><strong>Steam Workshop</strong></a> ·
    <a href="https://github.com/ZsombiiHUN/tactical-radio-environment/releases/latest"><strong>Download</strong></a> ·
    <a href="https://discord.gg/PguBGY63du"><strong>Discord</strong></a> ·
    <a href="#installation">Installation</a> ·
    <a href="docs/wiki/user/settings.md">Settings</a> ·
    <a href="#troubleshooting">Troubleshooting</a>
</p>

Talk to the people around you in the game world, and to everyone else over simulated military radios. TRE keeps the radios, racks and intercoms of [ACRE2](https://github.com/IDI-Systems/acre2), which it is a fork of, and adds 3D headphone audio, radios that break up the way real ones do, and a rewritten connection between the game and TeamSpeak.

> [!WARNING]
> TRE's DLLs are not whitelisted by BattlEye yet: play with BattlEye turned off for now.

## Features

<p align="center">
    <a href="docs/wiki/user/tre-features.md#sound"><img src="extras/workshop/v2/08_behind_you.jpg" width="49%" alt="3D headphone audio. Hear where they are: in front, behind, above."></a>
    <a href="docs/wiki/user/tre-features.md#sound"><img src="extras/workshop/v2/09_copy_that.jpg" width="49%" alt="Radio sound. Every radio has its own voice. Hear the signal fade before you lose it."></a>
    <a href="docs/wiki/user/radio-signal-loss.md"><img src="extras/workshop/v2/10_high_ground.jpg" width="49%" alt="One propagation model. Hills, woods, towns and vehicles all cost signal."></a>
    <a href="docs/wiki/frameworks/radio-jamming.md"><img src="extras/workshop/v2/12_jammed.jpg" width="49%" alt="Electronic warfare. Beat jamming with a ridge, a shorter hop or a new channel."></a>
</p>

- **3D headphone audio.** Hear whether a voice is in front, behind, above or below you, and whether you are in a building, a street or an open field.
- **Radios that sound like radios.** Plain channels hiss, fade and crackle like analog FM. Encrypted channels stay clean, then drop out.
- **Terrain that matters.** Hills, woods, towns, buildings and vehicles all cost signal, worked out from published ITU-R methods.
- **Radio jamming.** Mission makers and Zeus can place jammers. Change frequency, get behind a hill or destroy the jammer.
- **The battlefield on the radio.** Gunfire, explosions and engines around the talker go out with their voice (Windows 11).
- **Rules that fit the game.** No talking while unconscious, and no radio underwater or in handcuffs.
- **A faster TeamSpeak link.** Messages are handled as they arrive instead of about 64 per second, and a stalled TeamSpeak no longer freezes the game.

[All features, and a side-by-side with ACRE2](docs/wiki/user/tre-features.md)

## Works with Antistasi Ultimate

<p align="center">
    <a href="https://github.com/Antistasi-Ultimate-Community/A3-Antistasi-Ultimate"><img src="extras/logos/tre_works_with_antistasi_ultimate.png" width="635" alt="Works with Antistasi Ultimate"></a>
</p>

TRE support is now **merged into [Antistasi Ultimate](https://github.com/Antistasi-Ultimate-Community/A3-Antistasi-Ultimate)** ([PR #1154](https://github.com/Antistasi-Ultimate-Community/A3-Antistasi-Ultimate/pull/1154)) and will arrive in an upcoming release.

- **Enemy radio towers jam your radios.** The closer you are, the shorter your range, and hills shield you. Power and jammed frequencies grow with the war level. Capture or destroy the tower to stop it.
- **Electronic warfare vehicles.** From the war level you choose, an enemy convoy or land attack can bring a vehicle that jams radios until you destroy it.

Both are off by default. In the setup parameters under **Experimental Options**, turn on **TRE: enable radio jamming**. Then set **TRE: enemy EW vehicles from war level** if you want the vehicles too, and adjust **TRE: jamming strength** to taste.

<sup>Antistasi Ultimate logo used with permission. The Antistasi Ultimate team does not develop, endorse or support TRE beyond the integration code in their repository.</sup>

## Installation

**Requirements:** Windows 10 or newer, Arma 3, TeamSpeak 3 (3.6 or newer) or [Manpack](docs/wiki/user/installation.md#manpack-instead-of-teamspeak), [CBA_A3](https://steamcommunity.com/workshop/filedetails/?id=450814997). Do not load ACRE2 at the same time.

1. Subscribe to TRE on the [Steam Workshop](https://steamcommunity.com/sharedfiles/filedetails/?id=3854366586). The Launcher offers CBA_A3 along with it.
   Or download `tre-<version>.zip` from the [latest release](https://github.com/ZsombiiHUN/tactical-radio-environment/releases/latest), extract it (when updating, replace your old `@tre` folder) and in the Arma 3 Launcher open **Mods → … (More) → Add local mod** and pick the `@tre` folder.
2. In the Arma 3 Launcher enable **CBA_A3** and **TRE**, and disable **ACRE2**.
3. Close TeamSpeak 3, then start Arma 3 once. TRE copies its TeamSpeak plugin for you and shows a pop-up with the result.
   You can also copy `@tre\plugin\tre_win64.dll` to `%APPDATA%\TS3Client\plugins\` yourself.
4. In TeamSpeak 3 open **Tools → Options → Addons**, enable **TRE** and disable **ACRE2**. Switch back when you play on an ACRE2 server.

To use Manpack instead of TeamSpeak, see [the wiki](docs/wiki/user/installation.md#manpack-instead-of-teamspeak). Everyone on the game server has to use the same voice app.

> [!IMPORTANT]
> Everyone on the server, and the server itself, should run the same TRE version. In TeamSpeak, right-click your channel and choose **Check who has TRE** to see who is on which version.

**Servers that verify signatures** (`verifySignatures = 2`): copy the `.bikey` from `@tre\keys\` into the server's `keys` folder. Every release is signed with a new key, so replace the old one when you update.

## Settings

Everything is in **Options → Addon Options → TRE**, and the keys are under **Controls → Configure Addons → TRE**. The defaults are a good start; three are worth knowing:

- **Ctrl+Tab** changes how loud you speak, from whisper to shout. Holding **Tab** and scrolling does the same.
- **3D Headphone Audio** is on by default. Turn it off if you play on loudspeakers or surround sound.
- With 3D Headphone Audio on, turn off TeamSpeak's and Windows' own 3D sound (for example Windows Sonic) so it is not applied twice.

[All settings and keybinds](docs/wiki/user/settings.md)

## Moving from ACRE2

TRE replaces ACRE2; do not load both (TRE shows an error if you do).

**Keeps working:**
- Radio, rack and antenna class names (`ACRE_PRC152`, ...), `CfgAcre*` configs and public events.
- The `acre_api_fnc_*` functions and the other `acre_*` functions under their old names.
- The ACRE2 addon names (`acre_main`, `acre_sys_radio`, ...) as required addons, provided by the `tre_compat_acre` addon.

**Has to be set again:**
- CBA settings and keybinds are stored under new names (`tre_*`), so server settings files that force `acre_sys_*` settings and personal keybinds have to be set again.
- The TeamSpeak plugin is `tre_win64.dll`; disable the ACRE2 plugin in TeamSpeak.
- Radio terrain data for some DLC/CDLC terrains is not included (see [NOTICE.md](NOTICE.md)). On those maps the signal ignores hills.

## Troubleshooting

If TRE warns that ACRE2 is also loaded, disable the ACRE2 plugin under TeamSpeak **Tools → Options → Addons** and restart TeamSpeak.

<details>
<summary><strong>"TRE is not connected to TeamSpeak / Manpack"</strong></summary>
<br>

- Make sure TeamSpeak 3 is running and the **TRE** plugin is enabled in **Tools → Options → Addons**. In Manpack, look under **Settings → Plugins**.
- Be connected to a voice server. If TeamSpeak and Manpack are both connected, only the first one gets the game.
- Run both Arma 3 (and Steam) and TeamSpeak 3 as administrator, or neither.
- Make sure the ACRE2 plugin is disabled in TeamSpeak.

</details>

<details>
<summary><strong>Nobody can hear each other</strong></summary>
<br>

- Everyone needs the same TRE version. Use **Check who has TRE** in TeamSpeak to compare.
- Everyone has to be in the same TeamSpeak server and the TRE plugin has to be enabled for each of them.

</details>

<details>
<summary><strong>The plugin was not installed automatically</strong></summary>
<br>

Close TeamSpeak 3 and copy `@tre\plugin\tre_win64.dll` to `%APPDATA%\TS3Client\plugins\` yourself, then start TeamSpeak and enable **TRE** in **Tools → Options → Addons**.

</details>

<details>
<summary><strong>Radio beeps cannot be heard on a dedicated server</strong></summary>
<br>

If the `server.cfg` uses `allowedLoadFileExtensions[]` or `allowedPreprocessFileExtensions[]`, add `"b64"` to both.

</details>

<details>
<summary><strong>Voices sound strange, doubled or too wide</strong></summary>
<br>

Turn off Windows Sonic, Dolby Atmos for Headphones or TeamSpeak's own 3D sound while 3D Headphone Audio is on. If you play on loudspeakers or a surround system, turn 3D Headphone Audio off.

</details>

<details>
<summary><strong>"Insufficient client permissions (failed on i_channel_needed_subscribe_power)"</strong></summary>
<br>

This does not affect TRE. The plugin subscribes to all channels on the TeamSpeak server, and TeamSpeak shows this error for channels you are not allowed to subscribe to.

</details>

Still stuck? Ask on the [TRE Discord](https://discord.gg/PguBGY63du) or open an [issue](https://github.com/ZsombiiHUN/tactical-radio-environment/issues). More guides, many inherited from ACRE2, are in [`docs/wiki`](docs/wiki).

## How it works

```mermaid
flowchart LR
    A["Arma 3<br/>TRE addons (SQF)"] <--> B["tre_arma_x64.dll<br/>Arma extension"]
    B <-- "named pipe" --> C["tre_win64.dll<br/>TeamSpeak plugin"]
    C --> D["TeamSpeak 3<br/>voice and audio"]
```

The addons work out who can hear whom, over which radio and how well. The Arma extension passes this to the TeamSpeak plugin through a named pipe, and the plugin shapes every voice you hear: radio sound, muffling, 3D placement and room sound. `tre_steam_x64.dll` installs the TeamSpeak plugin when the game starts.

## Building from source

<details>
<summary>Addons, extensions, TeamSpeak plugin and tests</summary>
<br>

- **Addons:** [HEMTT](https://github.com/BrettMayson/HEMTT), `hemtt check` and `hemtt build`.
- **Extensions and TeamSpeak plugin:** CMake with Visual Studio 2022 in `extensions/`:
  ```
  cmake -S extensions -B build -A x64
  cmake --build build --config RelWithDebInfo
  ```
  Use `-A Win32` for the 32-bit DLLs. The old DirectX SDK is not needed; positional audio uses XAudio2 2.9 from Windows 10 and later.
- **Extension tests:** configure a separate build folder with `-DTRE_TEST_BUILD=ON`, build `Arma2TS ACRE2TS ACRE2Steam ts_host tre_audio_lab tre_presence_test tre_message_test`, then run `python extensions/tests/run_tests.py <build folder>`. Test builds use their own pipe names, so they can run next to a real game and TeamSpeak.
- **Two players in the real game:** `python tests/shakedown/run_manpack.py` starts an Arma server, two Arma clients and a Manpack for each of them on one PC with [Shakedown](https://github.com/casvanluijtelaar/shakedown), and checks what one player hears of the other: direct speech, every radio model and its settings, jamming, languages, god mode, spectators, Zeus, vehicle intercom, infantry phone and vehicle radios, unconsciousness, a crowd in the channel and a voice server restart. The top of the file says what it needs; `--only` runs some of the scenes. Mouse and keyboard are blocked in its two game windows, and a PC busy with something else makes voices break up.
- **Audio lab:** `tre_audio_lab test` checks the audio processing (radio voice, walls, direction); `tre_audio_lab render <voice.wav> <folder>` renders before/after WAV files from a 48 kHz 16-bit mono recording for listening.
- **Paths:** `python tools/check_paths.py` checks that every `\z\tre\addons\` file path in the addons exists.

Every push and pull request runs addon validators, HEMTT check, 64-bit and 32-bit extension builds with tests, and a full mod build on GitHub Actions ([`ci.yml`](.github/workflows/ci.yml)).

</details>

## Contributing

Bug reports, ideas and pull requests are welcome. Before reporting a bug, try to reproduce it with only `@CBA_A3` and `@tre` loaded. See [CONTRIBUTING.md](.github/CONTRIBUTING.md) and open an [issue](https://github.com/ZsombiiHUN/tactical-radio-environment/issues/new/choose).

## Support TRE

<p align="center">
    <a href="https://ko-fi.com/zsombii"><img src="extras/workshop/v2/28_donate_ask.png" width="720" alt="Keep TRE on the air: tip on Ko-fi or sponsor on GitHub"></a>
</p>

TRE is free and open source, and it stays that way. If it made your ops better and you want to help, you can support development:

- **[Ko-fi](https://ko-fi.com/zsombii)**: a one-off tip of any amount, no account needed.
- **[GitHub Sponsors](https://github.com/sponsors/ZsombiiHUN)**: monthly or one-time.

Donations go to me (ZsombiiHUN), the TRE maintainer, not to IDI-Systems or the ACRE2 Team. They pay for my time on TRE (bug fixes, new radios, compatibility work and support) and for project costs such as test hardware and the DLCs I test compatibility with. Progress toward the monthly goal is shown on Ko-fi.

Donating is always optional. Nothing in TRE is locked behind it, and supporters get no early builds or say over the roadmap. Rating TRE on the [Steam Workshop](https://steamcommunity.com/sharedfiles/filedetails/?id=3854366586), reporting bugs and sharing it with your unit help just as much.

## License and credits

TRE is licensed under the GNU General Public License v3 ([LICENSE](LICENSE)), the same as ACRE2. Some folders contain their own LICENSE file for differently licensed parts.

All original work is by **IDI-Systems, the ACRE2 Team and contributors**. TRE is a fork and is **not** affiliated with or endorsed by them. See the git history and [NOTICE.md](NOTICE.md), which also lists the files that were removed or replaced. The 3D headphone audio uses the [SADIE II](https://www.york.ac.uk/sadie-project/database.html) database (University of York, Apache License 2.0).
