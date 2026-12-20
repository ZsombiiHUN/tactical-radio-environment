<p align="center">
    <img src="extras/logos/tre_large-logo.png" width="220" alt="TRE - Tactical Radio Environment">
</p>

<h1 align="center">TRE - Tactical Radio Environment</h1>

<p align="center">
    <strong>Radio and voice communications for Arma 3, through TeamSpeak 3.</strong><br>
    3D headphone audio, radios that sound like real radios, and a rewritten game ↔ TeamSpeak connection.<br>
    A drop-in replacement for ACRE2.
</p>

<p align="center">
    <a href="https://github.com/ZsombiiHUN/tactical-radio-environment/releases/latest">
        <img src="https://img.shields.io/github/v/release/ZsombiiHUN/tactical-radio-environment?style=flat-square&label=Version" alt="TRE Version">
    </a>
    <a href="https://steamcommunity.com/sharedfiles/filedetails/?id=3854366586">
        <img src="https://img.shields.io/badge/Steam-Workshop-1b2838.svg?style=flat-square&logo=steam" alt="Steam Workshop">
    </a>
    <a href="https://github.com/ZsombiiHUN/tactical-radio-environment/actions/workflows/ci.yml">
        <img src="https://img.shields.io/github/actions/workflow/status/ZsombiiHUN/tactical-radio-environment/ci.yml?branch=main&style=flat-square&label=CI" alt="CI Status">
    </a>
    <a href="https://github.com/ZsombiiHUN/tactical-radio-environment/releases">
        <img src="https://img.shields.io/github/downloads/ZsombiiHUN/tactical-radio-environment/total?style=flat-square&label=Downloads" alt="Downloads">
    </a>
    <a href="https://github.com/ZsombiiHUN/tactical-radio-environment/issues">
        <img src="https://img.shields.io/github/issues-raw/ZsombiiHUN/tactical-radio-environment?style=flat-square&label=Issues" alt="Issues">
    </a>
    <a href="LICENSE">
        <img src="https://img.shields.io/badge/License-GPLv3-red.svg?style=flat-square" alt="License: GPLv3">
    </a>
</p>

<p align="center">
    <sup><strong>Requires the latest version of <a href="https://github.com/CBATeam/CBA_A3/releases">CBA A3</a>.</strong></sup>
</p>

<p align="center">
    <a href="#installation">Installation</a> •
    <a href="#features">Features</a> •
    <a href="#tre-and-acre2">TRE and ACRE2</a> •
    <a href="#settings">Settings</a> •
    <a href="#moving-from-acre2">Moving from ACRE2</a> •
    <a href="#troubleshooting">Troubleshooting</a> •
    <a href="#building-from-source">Building</a> •
    <a href="#support-tre">Support TRE</a>
</p>

---

**TRE** is a full radio and voice communications suite for Arma 3. Talk to the people around you in the game world, and to everyone else over simulated military radios, all through TeamSpeak 3.

TRE is a fork of [ACRE2](https://github.com/IDI-Systems/acre2) by IDI-Systems and the ACRE2 Team. It keeps everything ACRE2 does, adds realistic sound and gameplay rules, and fixes the connection between the game and TeamSpeak. It is **not** affiliated with or endorsed by IDI-Systems or the ACRE2 Team.

**Get it on the [Steam Workshop](https://steamcommunity.com/sharedfiles/filedetails/?id=3854366586)** or from the [latest release](https://github.com/ZsombiiHUN/tactical-radio-environment/releases/latest). Please [report bugs](https://github.com/ZsombiiHUN/tactical-radio-environment/issues).

> [!WARNING]
> TRE's DLLs are not whitelisted by BattlEye yet: play with BattlEye turned off for now.

## Highlights

<table>
<tr>
<td width="50%" valign="top">

### 🎧 3D headphone audio
Voices around you are placed with a measured head-related transfer function (SADIE II, KU100 dummy head). You hear whether someone is in front, behind, above or below you, and a light room sound tells you if you are in a building, a street or an open field.

</td>
<td width="50%" valign="top">

### 📻 Radios that sound like radios
Plain channels sound like analog FM: clean on a strong signal, then hiss, fading and crackle as it weakens, and a squelch tail at the end. Encrypted channels sound digital: clean, then robotic dropouts, then silence.

</td>
</tr>
<tr>
<td width="50%" valign="top">

### ⚡ Rewritten game ↔ TeamSpeak link
The TeamSpeak plugin handles messages as they arrive instead of about 64 per second, so busy scenes no longer lag. A stalled TeamSpeak can no longer freeze the game, and disconnects are noticed at once.

</td>
<td width="50%" valign="top">

### 🔁 Drop-in ACRE2 replacement
Radio class names, `CfgAcre*` configs, public events and the `acre_api_fnc_*` functions are unchanged. Missions and mods made for ACRE2 keep working.

</td>
</tr>
</table>

## Installation

**Requirements:** Windows 10 or newer, Arma 3, TeamSpeak 3 (3.6 or newer), [CBA_A3](https://steamcommunity.com/workshop/filedetails/?id=450814997). Do not load ACRE2 at the same time.

1. Subscribe to TRE on the [Steam Workshop](https://steamcommunity.com/sharedfiles/filedetails/?id=3854366586). The Launcher offers CBA_A3 along with it.
   Or download `tre-<version>.zip` from the [latest release](https://github.com/ZsombiiHUN/tactical-radio-environment/releases/latest), extract it (when updating, replace your old `@tre` folder) and in the Arma 3 Launcher open **Mods → … (More) → Add local mod** and pick the `@tre` folder.
2. In the Arma 3 Launcher enable **CBA_A3** and **TRE**, and disable **ACRE2**.
3. Close TeamSpeak 3, then start Arma 3 once. TRE copies its TeamSpeak plugin for you and shows a pop-up with the result.
   You can also copy `@tre\plugin\tre_win64.dll` to `%APPDATA%\TS3Client\plugins\` yourself.
4. In TeamSpeak 3 open **Tools → Options → Addons**, enable **TRE** and disable **ACRE2**. Switch back when you play on an ACRE2 server.

> [!IMPORTANT]
> Everyone on the server, and the server itself, should run the same TRE version. In TeamSpeak, right-click your channel and choose **Check who has TRE** to see who is on which version.

**Servers that verify signatures** (`verifySignatures = 2`): copy the `.bikey` from `@tre\keys\` into the server's `keys` folder. Every release is signed with a new key, so replace the old one when you update.

## Antistasi Ultimate

<p align="center">
    <img src="extras/logos/tre_works_with_antistasi_ultimate.png" width="635" alt="Works with Antistasi Ultimate">
</p>

[Antistasi Ultimate](https://github.com/Antistasi-Ultimate-Community/A3-Antistasi-Ultimate) supports TRE natively (from its next release, [PR #1154](https://github.com/Antistasi-Ultimate-Community/A3-Antistasi-Ultimate/pull/1154)):

- Enemy-held radio towers jam radios around them. The jamming gets stronger as the war level rises.
- Enemy convoys and land attacks can bring an electronic warfare truck that jams radios until it is destroyed.
- Three setup parameters, in the Experimental section: tower jamming (off by default), jamming power and the war level for EW trucks.

<sup>Antistasi Ultimate logo used with permission. The Antistasi Ultimate team does not develop, endorse or support TRE beyond the integration code in their repository.</sup>

## Features

### Sound

- **3D headphone audio** (on by default)
  - Nearby voices and radio loudspeakers are placed around you with a measured HRTF instead of being panned left or right. Turning your head, including free look and TrackIR, moves them around you, which makes front and back easy to tell apart.
  - Each ear gets its own arrival time and tone, blended smoothly between 1,368 measured directions, so moving voices and head turns do not click.
  - A voice right next to you is much louder in the near ear, like a whisper.
  - A light room sound adds the echo of the space around you, measured from the buildings and vehicles around you every half second.
- **Realistic radio voice** (on by default)
  - A microphone AGC, limiter and 300-3000 Hz voice band, so quiet and loud talkers come through at a similar level without harsh clipping.
  - Analog FM on plain channels and digital voice on encrypted channels, each failing the way the real thing does as the signal gets weaker.
- **Walls and objects muffle** voices and radio loudspeakers (high frequencies are cut) instead of only turning them down.
- **Vehicle cabins** give voices inside a vehicle a boxy, closed-in tone.
- **Distance and facing:** voices get duller with distance and when the talker faces away from you.

### Radio signal

- **One realistic propagation model** built from ITU-R Recommendations instead of four to choose from: terrain and Earth curvature (P.452 delta-Bullington), ground near the antennas (P.2108), woodland (P.833), towns and buildings (P.2108, P.2109), radio noise (P.372) and location variability (P.1812).
- **Height matters:** hills, roofs, towers and masts reach further; standing, kneeling and prone change the height of a worn radio's antenna.
- **Surroundings matter:** forests block the 2.4 GHz AN/PRC-343 but barely VHF, towns are noisy for low VHF, radios lose signal indoors and inside closed vehicles.
- **Ranges checked against real radios:** about 0.7 km for the AN/PRC-343 (real: about 500 m) and 13 km for a 5 W VHF manpack on open ground (planning range: 5-10 km). Soldiers close together always hear each other, and the signal changes smoothly as you move, never flickers.

### Gameplay

- **Unconscious players cannot speak** (vanilla incapacitated, ACE and KAT). No direct speech, radio, intercom or Zeus camera talk; held talk keys are released, and speech comes back when they wake up. Spectators are not affected. With [UM] ACE Medical Additions' "Voice while unconscious" on, that mod decides instead, spectator channel included.
- **AN/PRC-163** two-channel handheld: listen to two nets at once, each in its own ear and at its own volume, and transmit on either one (keybinds **Multi-Channel Radio Transmit on Channel 1/2**). See [the radio page](docs/wiki/radios/an-prc-163.md).
- **New radios in one command:** `tools/new_radio.py` copies a working radio as a new addon; `tools/radio_checker.py` checks that every radio is wired up. See [Creating New Radio](docs/wiki/frameworks/creating-new-radio.md).
- **Radios do not work underwater** or when your hands are tied or you are surrendering (ACE captives).
- **Radio jammers** (Eden and Zeus modules, `tre_api_fnc_addJammer`): radios near a jammer on its band lose range through the same propagation model, so terrain shields you. Analog radios hiss even with nobody talking, digital ones drop out; change frequency, get behind a hill or destroy the jammer. See [Radio Jamming](https://github.com/ZsombiiHUN/tactical-radio-environment/blob/main/docs/wiki/frameworks/radio-jamming.md).
- Earplugs, combat deafness and unconscious hearing from ACE keep working as they do with ACRE2.

### TeamSpeak

- **See who has TRE:** click a user and TeamSpeak's info panel shows whether they have TRE (or ACRE2 instead), their version, whether they are in Arma, and a warning when their version differs from yours.
- **Check a whole channel:** right-click a channel and choose **Check who has TRE** (or **Plugins → Check who has TRE in my channel**). The chat tab lists everyone with a green, amber or red dot.

### Everything from ACRE2

<details>
<summary>Radios, racks, antennas, intercoms, Babel and the frameworks</summary>
<br>

- Accurate simulations of AN/PRC-343, AN/PRC-77, AN/PRC-148, AN/PRC-117F, AN/PRC-152, SEM 52 SL, SEM 70, BF-888S.
- Vehicle racks AN/VRC-64, AN/VRC-103, AN/VRC-110, AN/VRC-111, SEM90.
- Deployable antennas and a ground spike antenna for better signal.
- Real time voice occlusion for world objects, including buildings.
- Babel language system for virtual languages between players.
- Multi-channel audio, so people on the radio can be heard locally as well.
- Radios with external speakers, and sharing your radios with other players.
- Zeus and spectator integration.
- Documented frameworks for creating radios, game modes (persistent world, replays, logging, external data storage, external radio control), intercom systems and infantry phones, and vehicle racks.
- Sound configs that can be patched by other Arma addons.
- Radio presets for mission makers, with an API (see the ACRE2 implementation in [TMF](https://github.com/TMF3/TMF) for an example).
- Configurable vehicle sound occlusion.

</details>

## TRE and ACRE2

| | ACRE2 | TRE |
|---|:---:|:---:|
| Radios, racks, antennas, intercoms, Babel | ✅ | ✅ |
| ACRE2 missions, class names and `acre_api_fnc_*` | ✅ | ✅ |
| Game → TeamSpeak messages | about 64 per second | as they arrive |
| A stalled TeamSpeak can freeze the game | yes | no |
| Disconnect detected after | 5 seconds | at once |
| 3D headphone audio (HRTF) and room sound | ❌ | ✅ |
| Analog and digital radio sound | hiss even at full signal | ✅ |
| Signal model | 4 models, terrain only | 1 model: terrain, woods, towns, buildings, vehicles, noise |
| Walls muffle sound | volume only | ✅ |
| Vehicle cabin sound | ❌ | ✅ |
| Battlefield sound comes through on the radio | ❌ | ✅ |
| Unconscious players muted | ❌ | ✅ |
| AI hear players talk | in the open only, up to ~90 m for a normal voice | realistic: distance, terrain, walls, vehicles, weather, gunfire |
| No radio underwater or when restrained | ❌ | ✅ |
| See who has TRE in TeamSpeak | ❌ | ✅ |
| Needs the old DirectX SDK to build | yes | no |

<details>
<summary>All fixes compared to ACRE2</summary>
<br>

- **Connection:** the Arma extension uses `RVExtensionArgs` / `RVExtensionRegisterCallback`, sends on a background thread and delivers incoming messages through the `ExtensionCallback` event instead of polling every frame. Oversized messages are reassembled instead of being split.
- **Signal:** two of your radios receiving the same transmitter no longer share one signal result, and signal quality no longer lags one calculation behind (transmissions could start silent).
- **Audio:** the lowered-headset volume no longer compounds per speaker, the radio sample cache is keyed correctly, and stale occlusion values no longer cause volume flicker near buildings.
- **Plugin safety:** the number of radio channels sent from the game is bounds-checked, and buffer overflows, leaks and mismatched frees found by MSVC `/analyze` are fixed.
- **More:** a memory leak in positional audio when 3D positioning is off, a `<null>` value in a message shifting all later values, and the radio loudspeaker setting being read only for the first radio.
- **VIC-3 intercom panel:** new artwork, and the intercom knob now shows its real position.

</details>

## Settings

Your voice has five levels: whisper, quiet, normal, loud and shout. **Ctrl+Tab** steps to the next one (normal, loud, shout, whisper, quiet); holding **Tab** and scrolling picks one directly. Both show the same voice level display, which you can move or resize in the layout editor (Options → Game → Layout). Change the keys under Configure Addons in the controls menu. The server's voice curve determines how far you carry.

Enhanced Audio plays a short sound when a transmission starts, chosen per radio family under Radio receive sound: Tones (default), Static or the classic click. Encrypted channels have their own sound. Radios without a configured family keep the original click.

See the [TMF example and JSRS test notes](docs/wiki/user/tmf-jsrs.md) for multiplayer setup and test results.

All settings are in **Options → Addon Options → TRE**.

| Setting | Default | Who sets it | What it does |
|---|:---:|---|---|
| Room sound strength | 100% | Each player | Scales reverb with 3D Headphone Audio enabled. |
| 3D headphone intensity | 100% | Each player | Blends stereo panning and HRTF. |
| Radio noise level | 100% | Each player | Adjusts static and crackle independently of voice. |
| Radio sidetone | 0% | Each player | Plays a filtered copy of your microphone locally in the selected radio ear during PTT. |
| Allow showing who is talking on the radio | Off | Server | Permits a speaker list for decoded radio traffic. |
| Show who is talking on the radio | Off | Each player | Shows radio, channel and name. Choose left or right under Talker list side. Full-duplex and spectator overrides are excluded. |
| Analog squelch tail | On | Each player | Switch off to use a short click at the end of reception. |
| Headset radio ignores earplugs | On | Each player | ACE hearing protection leaves raised headsets clear. Injury and unconsciousness still apply. |
| Remember radio volume and ear | Off | Each player | Reuse your choices by model on newly issued radios, separately for M1 and M2. |
| Radio reminders | On | Each player | Blocked transmission reasons, a one-time PRC-163 tip and a reminder on first reception after lowering your headset. |
| Radio receive sound | Tones | Each player | Sound when a transmission starts. Tones: key-up tones per radio family. Static: short static bursts and clicks per radio family, a hiss and beep on encrypted channels. Classic click: the ACRE2 click. |
| Enhanced Audio | On | Each player | Realistic radio voice, muffling walls, distance and facing. Off gives the ACRE2 sound. |
| 3D Headphone Audio | On | Each player | HRTF placement and room sound. Turn it off for loudspeakers or surround sound. |
| Unconscious players cannot speak | On | Server | Mutes unconscious players. |
| Radios do not work underwater | On | Server | Blocks radios when your head is underwater. |
| Restrained players cannot use radios | On | Server | Blocks radios for handcuffed or surrendering players (ACE). |
| AI Voice Detection | 1 | Server | How well AI hears players talking: a normal voice carries about 15-30 m, a yell about 100-170 m. Hills, walls, vehicles, weather, engines and gunfire make it harder. 2 = 6 dB louder, 0.5 = 6 dB quieter, 0 = off. |
| Battlefield sound on the radio | On | Server | Gunfire, explosions and engines around a talker go out on the radio with their voice; players next to them do not hear it twice. Also: level. Needs Windows 11 and Opus Voice quality 5+. See [the wiki page](docs/wiki/user/radio-background.md). |
| AN/PRC-163 band limits | Off | Server | Each channel of the AN/PRC-163 only receives and transmits in its own frequency bands (M1: 30-512 MHz, M2: 225-450 MHz). Off: both channels use every preset. |
| Jamming | On | Server | Jammers placed by the mission or Zeus degrade radios. Also: jammer strength, cut-off distance (5 km), whether jammers affect every side, range of each kind of radio under jamming, which players may add jammers. |

> [!TIP]
> With 3D Headphone Audio on, turn off TeamSpeak's and Windows' own 3D sound (for example Windows Sonic) so it is not applied twice.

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

## How it works

```mermaid
flowchart LR
    A["Arma 3<br/>TRE addons (SQF)"] <--> B["tre_arma_x64.dll<br/>Arma extension"]
    B <-- "named pipe" --> C["tre_win64.dll<br/>TeamSpeak plugin"]
    C --> D["TeamSpeak 3<br/>voice and audio"]
```

The addons work out who can hear whom, over which radio and how well. The Arma extension passes this to the TeamSpeak plugin through a named pipe, and the plugin shapes every voice you hear: radio sound, muffling, 3D placement and room sound. `tre_steam_x64.dll` installs the TeamSpeak plugin when the game starts.

### Quick radio switch

Bind **Quick radio switch (hold)** under Controls → Configure Addons → TRE. While holding it, scroll to cycle radios, use Up/Down to step channels on supported radios and Left/Right to choose an ear. Home selects both ears. Release to resume normal controls.

## Troubleshooting

If TRE warns that ACRE2 is also loaded, disable the ACRE2 plugin under TeamSpeak **Tools → Options → Addons** and restart TeamSpeak.

<details>
<summary><strong>"TRE is not connected to TeamSpeak"</strong></summary>
<br>

- Make sure TeamSpeak 3 is running and the **TRE** plugin is enabled in **Tools → Options → Addons**.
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

More guides, inherited from ACRE2, are in [`docs/wiki`](docs/wiki).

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

All original work is by **IDI-Systems, the ACRE2 Team and contributors**; see the git history and [NOTICE.md](NOTICE.md), which also lists the files that were removed or replaced. The 3D headphone audio uses the [SADIE II](https://www.york.ac.uk/sadie-project/database.html) database (University of York, Apache License 2.0).
