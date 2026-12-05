# TRE - Tactical Radio Environment

**TRE** is a radio and voice communications suite for Arma 3 that works through TeamSpeak 3. It is a fork of [ACRE2](https://github.com/IDI-Systems/acre2) by IDI-Systems and the ACRE2 Team, and is **not** affiliated with or endorsed by them.

Requires the latest version of [CBA A3](https://github.com/CBATeam/CBA_A3/releases).

> **Status: work in progress.** TRE has not been released and has not been tested in-game yet. It still uses ACRE2's internal names (`acre_*` functions, PBOs, TeamSpeak plugin), so it cannot be loaded at the same time as ACRE2.

### What TRE changes compared to ACRE2

- **Arma ↔ TeamSpeak connection rewritten.**
  - The TeamSpeak plugin processes messages as they arrive. ACRE2 handles about 64 per second, which causes lag in busy scenes.
  - The Arma extension uses the newer `RVExtensionArgs` / `RVExtensionRegisterCallback` interface, sends on a background thread (so a stalled TeamSpeak can no longer freeze the game), and delivers incoming messages through the `ExtensionCallback` event instead of polling every frame.
  - Disconnects are detected immediately instead of after 5 seconds, and oversized messages are reassembled instead of being split.
- **Signal fixes:** two of your radios receiving the same transmitter no longer share one signal result, and signal quality no longer lags one calculation behind (transmissions could start silent).
- **Audio fixes:** the lowered-headset volume no longer compounds per speaker, the radio sample cache is keyed correctly, and stale occlusion values no longer cause volume flicker near buildings.
- **Plugin safety:** the number of radio channels sent from the game is bounds-checked.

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

### Building

The build follows ACRE2's tooling: [HEMTT](https://github.com/BrettMayson/HEMTT) for the addons (`hemtt build`), and CMake with Visual Studio 2022 for the extensions and the TeamSpeak plugin in `extensions/`.

### License and credits

TRE is licensed under the GNU General Public License v3 ([LICENSE](LICENSE)), the same as ACRE2. All original work is by IDI-Systems and the ACRE2 Team and contributors; see the git history and [NOTICE.md](NOTICE.md). Some folders contain their own LICENSE file with different terms; see NOTICE.md before redistributing.
