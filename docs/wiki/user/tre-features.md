---
title: What TRE Adds
---

Everything TRE does on top of ACRE2, in detail. For a short overview see the [README](https://github.com/ZsombiiHUN/tactical-radio-environment).

## Sound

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

## Radio signal

- **One realistic propagation model** built from ITU-R Recommendations instead of four to choose from: terrain and Earth curvature (P.452 delta-Bullington), ground near the antennas (P.2108), woodland (P.833), towns and buildings (P.2108, P.2109), radio noise (P.372) and location variability (P.1812).
- **Height matters:** hills, roofs, towers and masts reach further; standing, kneeling and prone change the height of a worn radio's antenna.
- **Surroundings matter:** forests block the 2.4 GHz AN/PRC-343 but barely VHF, towns are noisy for low VHF, radios lose signal indoors and inside closed vehicles.
- **Ranges checked against real radios:** about 0.7 km for the AN/PRC-343 (real: about 500 m) and 13 km for a 5 W VHF manpack on open ground (planning range: 5-10 km). Soldiers close together always hear each other, and the signal changes smoothly as you move, never flickers.

## Gameplay

- **Unconscious players cannot speak** (vanilla incapacitated, ACE and KAT). No direct speech, radio, intercom or Zeus camera talk; held talk keys are released, and speech comes back when they wake up. Spectators are not affected. With [UM] ACE Medical Additions' "Voice while unconscious" on, that mod decides instead, spectator channel included.
- **AN/PRC-163** two-channel handheld: listen to two nets at once, each in its own ear and at its own volume, and transmit on either one (keybinds **Multi-Channel Radio Transmit on Channel 1/2**). See [the radio page](../radios/an-prc-163.md).
- **New radios in one command:** `tools/new_radio.py` copies a working radio as a new addon; `tools/radio_checker.py` checks that every radio is wired up. See [Creating New Radio](../frameworks/creating-new-radio.md).
- **Radios do not work underwater** or when your hands are tied or you are surrendering (ACE captives).
- **Radio jammers** (Eden and Zeus modules, `tre_api_fnc_addJammer`): radios near a jammer on its band lose range through the same propagation model, so terrain shields you. Analog radios hiss even with nobody talking, digital ones drop out; change frequency, get behind a hill or destroy the jammer. See [Radio Jamming](../frameworks/radio-jamming.md).
- **RJ-1 soldier-worn jammer**: 10 W with five presets from the mission, for one soldier to carry. See [Radio Jamming](../frameworks/radio-jamming.md#rj-1-soldier-worn-jammer).
- **RB-2 rescue beacon and DF-2 homing receiver**: the beacon reports its position to its own side by satellite and sends a homing signal that anyone can track by walking towards the strongest reading. See [Rescue Beacon and Direction Finder](../frameworks/emergency-beacons.md).
- Earplugs, combat deafness and unconscious hearing from ACE keep working as they do with ACRE2.

## TeamSpeak

- **See who has TRE:** click a user and TeamSpeak's info panel shows whether they have TRE (or ACRE2 instead), their version, whether they are in Arma, and a warning when their version differs from yours.
- **Check a whole channel:** right-click a channel and choose **Check who has TRE** (or **Plugins → Check who has TRE in my channel**). The chat tab lists everyone with a green, amber or red dot.

## Everything from ACRE2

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

## Side by side with ACRE2

| | ACRE2 | TRE |
|---|:---:|:---:|
| Radios, racks, antennas, intercoms, Babel | Yes | Yes |
| ACRE2 missions, class names and `acre_api_fnc_*` | Yes | Yes |
| Game → TeamSpeak messages | about 64 per second | as they arrive |
| A stalled TeamSpeak can freeze the game | Yes | No |
| Disconnect detected after | 5 seconds | at once |
| 3D headphone audio (HRTF) and room sound | No | Yes |
| Analog and digital radio sound | hiss even at full signal | Yes |
| Signal model | 4 models, terrain only | 1 model: terrain, woods, towns, buildings, vehicles, noise |
| Walls muffle sound | volume only | Yes |
| Vehicle cabin sound | No | Yes |
| Battlefield sound comes through on the radio | No | Yes |
| Unconscious players muted | No | Yes |
| AI hear players talk | in the open only, up to ~90 m for a normal voice | realistic: distance, terrain, walls, vehicles, weather, gunfire |
| No radio underwater or when restrained | No | Yes |
| See who has TRE in TeamSpeak | No | Yes |
| Needs the old DirectX SDK to build | Yes | No |

## All fixes compared to ACRE2

- **Connection:** the Arma extension uses `RVExtensionArgs` / `RVExtensionRegisterCallback`, sends on a background thread and delivers incoming messages through the `ExtensionCallback` event instead of polling every frame. Oversized messages are reassembled instead of being split.
- **Signal:** two of your radios receiving the same transmitter no longer share one signal result, and signal quality no longer lags one calculation behind (transmissions could start silent).
- **Audio:** the lowered-headset volume no longer compounds per speaker, the radio sample cache is keyed correctly, and stale occlusion values no longer cause volume flicker near buildings.
- **Plugin safety:** the number of radio channels sent from the game is bounds-checked, and buffer overflows, leaks and mismatched frees found by MSVC `/analyze` are fixed.
- **More:** a memory leak in positional audio when 3D positioning is off, a `<null>` value in a message shifting all later values, and the radio loudspeaker setting being read only for the first radio.
- **VIC-3 intercom panel:** new artwork, and the intercom knob now shows its real position.
