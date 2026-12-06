# TRE - Tactical Radio Environment

**TRE** is a radio and voice communications suite for Arma 3 that works through TeamSpeak 3. It is a fork of [ACRE2](https://github.com/IDI-Systems/acre2) by IDI-Systems and the ACRE2 Team, and is **not** affiliated with or endorsed by them.

Requires the latest version of [CBA A3](https://github.com/CBATeam/CBA_A3/releases).

> **Status: work in progress.** TRE has not been released and has not been tested in-game yet.

### Moving from ACRE2

TRE replaces ACRE2; do not load both (TRE shows an error if you do). Missions and mods made for ACRE2 keep working:

- Radio, rack and antenna class names (`ACRE_PRC152`, ...), `CfgAcre*` configs and public events are unchanged.
- The `acre_api_fnc_*` functions and the other `acre_*` functions are available under their old names, and the ACRE2 addon names (`acre_main`, `acre_sys_radio`, ...) can still be listed as required addons (the `tre_compat_acre` addon provides these).

Things that do not carry over:

- CBA settings and keybinds are stored under new names (`tre_*`), so server settings files that force `acre_sys_*` settings and personal keybinds have to be set again.
- The TeamSpeak plugin is `tre_win64.dll`; remove the old ACRE2 plugin from TeamSpeak.
- Radio terrain data for some DLC/CDLC terrains is not included (see [NOTICE.md](NOTICE.md)); on those maps signal ignores terrain.

### What TRE changes compared to ACRE2

- **Arma ↔ TeamSpeak connection rewritten.**
  - The TeamSpeak plugin processes messages as they arrive. ACRE2 handles about 64 per second, which causes lag in busy scenes.
  - The Arma extension uses the newer `RVExtensionArgs` / `RVExtensionRegisterCallback` interface, sends on a background thread (so a stalled TeamSpeak can no longer freeze the game), and delivers incoming messages through the `ExtensionCallback` event instead of polling every frame.
  - Disconnects are detected immediately instead of after 5 seconds, and oversized messages are reassembled instead of being split.
- **Signal fixes:** two of your radios receiving the same transmitter no longer share one signal result, and signal quality no longer lags one calculation behind (transmissions could start silent).
- **Audio fixes:** the lowered-headset volume no longer compounds per speaker, the radio sample cache is keyed correctly, and stale occlusion values no longer cause volume flicker near buildings.
- **Plugin safety:** the number of radio channels sent from the game is bounds-checked, and buffer overflows, leaks and mismatched frees found by MSVC `/analyze` are fixed.
- **VIC-3 intercom panel:** new artwork, and the intercom knob now shows its real position.
- **More realistic sound** (CBA setting *Enhanced Audio*, on by default; turn it off for the ACRE2 sound):
  - Radio voice goes through a microphone AGC and limiter and a 300-3000 Hz voice band, so quiet and loud talkers come through at a similar level without harsh clipping.
  - Plain (unencrypted) channels sound like analog FM: clean on a strong signal, then hiss, fading and threshold crackle as the signal weakens, and a short squelch tail when a transmission ends. ACRE2 added hiss even at full signal.
  - Encrypted channels sound like digital voice: clean until the signal gets weak, then robotic repeated frames and dropouts, then silence.
  - Walls and objects muffle voices and radio loudspeakers (high frequencies are cut), instead of only turning them down. ACRE2 contained a muffling filter that was never used.
  - Voices in the world get duller with distance and when the talker faces away. With *3D Headphone Audio* off they also get slightly duller behind you, and on stereo output the far ear hears them up to 0.66 ms later.
- **3D headphone audio** (CBA setting *3D Headphone Audio*, on by default; turn it off for loudspeakers or surround sound):
  - Nearby voices and radio loudspeakers are placed around you with a measured head-related transfer function (HRTF, SADIE II KU100 dummy head) instead of being panned left or right: you hear whether someone is in front, behind, above or below you. Turning your head (including free look and TrackIR) moves them around you, which is what makes front and back easy to tell apart.
  - Each ear gets its own arrival time and tone, blended smoothly between 1,368 measured directions, so moving voices and head turns do not click.
  - A voice right next to you is much louder in the near ear, like a whisper.
  - A light room sound adds the echo of the space around you (a room, a street, an open field; measured from the buildings around you every half second), which makes voices sound outside your head instead of inside it.
  - Turn off TeamSpeak's and Windows' own 3D sound (for example Windows Sonic) so it is not applied twice.
- **See who has TRE in TeamSpeak:**
  - Click a user: TeamSpeak's info panel shows whether they have TRE (or ACRE2 instead), their TRE version, whether they are in Arma, and a warning when their version differs from yours.
  - Right-click a channel and choose *Check who has TRE* (or *Plugins → Check who has TRE in my channel*): the chat tab lists everyone in the channel with a green, amber or red dot.
- **More fixes:** a memory leak in positional audio when 3D positioning is turned off, a `<null>` value in a message shifting all later values, and the radio loudspeaker setting being read only for the first radio.

### Features

- Accurate simulations of AN/PRC-343, AN/PRC-77, AN/PRC-148, AN/PRC-117F, AN/PRC-152, SEM 52 SL, SEM 70, BF-888S.
- Vehicle racks AN/VRC-64, AN/VRC-103, AN/VRC-110, AN/VRC-111, SEM90.
- Deployable antennas.
- Real time voice occlusion for world objects, including buildings.
- Babel language system that allows you to implement virtual languages on other players.
- Multi-channel audio, allowing people on the radio to be heard locally as well.
- Radios with external speakers.
- Possibility to share owned radios with other players.
- Highly detailed radio signal simulation.
- Zeus and spectator modes integration.
- Multiple signal propagation models: Arcade, LOS Single path, LOS Multipath (default) and, experimentally, the Longley-Rice (ITM) model.
- A highly customizable and documented framework for the creation of radios.
- A highly customizable and documented framework for implementing different game modes (persistent world, replays, logging, external data storage, external radio control).
- A highly customizable and documented framework for implementing intercom systems and infantry phones.
- A highly customizable and documented framework for implementing vehicle racks and their integration into the intercom system.
- Customizable sound configs that allow traditional patching of sounds played in TRE via Arma addons.
- Customizable radio presets, allowing mission makers to define radio presets as well as an API to take advantage of (as an example see the ACRE2 implementation in the [TMF](https://github.com/TMF3/TMF)).
- Enhanced and easily configurable vehicle sound occlusion.
- Ground spike antenna for improved signal quality.

### Building and testing

- Addons: [HEMTT](https://github.com/BrettMayson/HEMTT) `hemtt check` and `hemtt build`.
- Extensions and TeamSpeak plugin: CMake with Visual Studio 2022 in `extensions/`, for example `cmake -S extensions -B build -A x64` then `cmake --build build --config RelWithDebInfo`. Use `-A Win32` for the 32-bit DLLs. The old DirectX SDK is no longer needed; positional audio uses XAudio2 2.9 from Windows 10 and later.
- Extension tests: configure a separate build folder with `-DTRE_TEST_BUILD=ON`, build `Arma2TS ACRE2TS ACRE2Steam ts_host tre_audio_lab tre_presence_test`, then run `python extensions/tests/run_tests.py <build folder>`. Test builds use their own pipe names, so they can run next to a real game and TeamSpeak.
- Audio: `tre_audio_lab test` checks the audio processing (radio voice, walls, direction); `tre_audio_lab render <voice.wav> <folder>` renders before/after WAV files from a 48 kHz 16-bit mono recording for listening.
- Every push and pull request runs these on GitHub Actions (`.github/workflows/ci.yml`): addon validators, HEMTT check, 64-bit and 32-bit extension builds with tests, and a full mod build.
- `python tools/check_paths.py` checks that every `\z\tre\addons\` file path in the addons exists.

### License and credits

TRE is licensed under the GNU General Public License v3 ([LICENSE](LICENSE)), the same as ACRE2. All original work is by IDI-Systems and the ACRE2 Team and contributors; see the git history and [NOTICE.md](NOTICE.md). See NOTICE.md for files that were removed or replaced.
