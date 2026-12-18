## New
- **AN/PRC-163 (#97):** a two-channel handheld radio (`ACRE_PRC163`). Both channels receive at once, each in its own ear and at its own volume, with its own sound in the plugin. Transmit on the channel in focus, or on channel 1 or 2 with the new keybinds **Multi-Channel Radio Transmit on Channel 1/2** (unbound by default). Presets match the AN/PRC-152's. The server setting **AN/PRC-163 band limits** (off by default) keeps each channel in its real bands.
- **Adding radios:** `tools/new_radio.py` starts a new radio from a copy of an existing one. `tools/radio_checker.py` (in CI) checks that every radio is wired up. Radio specifics that were hardcoded in TRE (gestures, loudspeaker and audio sources, channel name field, fast channel switching, side presets, vehicle racks, ground spike antennas) are now `tre_*` properties of the radio's config. Multi-channel radios are supported by the core. See [Creating New Radio](https://github.com/ZsombiiHUN/tactical-radio-environment/blob/main/docs/wiki/frameworks/creating-new-radio.md).

## Fixes
- **Spectated talker's voice position (#89):** when spectating a player in first person (ACE or Arma spectator), their voice came from behind and to the side. It now comes from inside your head, like your own voice.
- **API:** `tre_api_fnc_setRadioSpeaker` and `tre_api_fnc_setRadioAudioSource` returned nothing on success; they now return `true` as documented.
- **Radio range at forest edges (#78)** now accounts for trees along the path toward the other antenna. Trees behind you have less effect when you transmit into a clearing.
