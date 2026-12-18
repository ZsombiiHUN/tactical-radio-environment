---
title: Creating New Radio
---

Every radio in TRE is an addon (`addons/sys_<radio>`): an item (`CfgWeapons`), a radio component with its event handlers (`CfgAcreComponents`, in `CfgAcreRadios.hpp`), the functions behind them, and a panel. Every radio object is unique and keeps its own settings (volume, channels, knob positions): pick up someone else's radio and it is as they left it. TRE syncs these settings between clients as long as the radio keeps them in its data model, as described below.

## Quick start

Start from a copy of a working radio:

```
python3 tools/new_radio.py prc999 --display "AN/PRC-999" --template bf888s
```

It copies `addons/sys_bf888s` to `addons/sys_prc999`, renames its identifiers (`ACRE_BF888S` to `ACRE_PRC999`, `tre_sys_bf888s_fnc_*` to `tre_sys_prc999_fnc_*`, ...) and gives it the shared reception logic. It also adds the radio to the radio supply crate, the class name list, the docs sidebar (with a page `docs/wiki/radios/an-prc-999.md`) and the propagation test. `--dry-run` lists what it would write.

Templates:

- `bf888s`: the simplest, single channel, no menus
- `sem52sl`, `prc343`: simple military radios
- `prc152`, `prc148`, `prc117f`: full menu radios
- `prc163`: two channels (see [Multi-channel radios](#multi-channel-radios))

The copy works in game as it is, with the template's model, panel, presets, sound and stats. Change those next, then check:

```
python3 tools/radio_checker.py
python3 tools/radio_stats_checker.py
hemtt check
```

`tools/radio_checker.py` runs in CI. It checks that every event handler of the radio is a compiled function of its addon and that the required events are handled. It also checks the sound model, the `tre_*` properties below, the radio supply crate and the class name list.

## Data model

When a player gets a radio it is initialized (`initializeComponent`, the radio's `fnc_initializeRadio`): its settings are created from the active preset, which is `default` unless a mission sets another (`["ACRE_PRC343", "default2"] call tre_api_fnc_setPreset`).

### Radio presets

Presets store the channel settings. Give every radio 4 presets on separate frequencies, so that sides do not hear each other:

```
default - This is the default preset
default2 - Given to east side by modules
default3 - Given to west side by modules
default4 - Given to independent side by modules
```

`fnc_presetInformation.sqf` (or `fnc_preset_information.sqf`) creates them. With `tre_sidePresets = 1` in `CfgWeapons`, `tre_api_fnc_setupMission` gives each side its preset.

### General radio settings

`fnc_initializeRadio.sqf` sets up the radio's own settings: power, volume, ear, audio path.

### Events

The radio's events are mapped to its functions in `CfgAcreRadios.hpp`, `class Interfaces`. The full list, with the required ones, is in `addons/sys_data/CfgAcreInterface.hpp`. The templates define all of them.

```
getChannelData - Get the data for the specified channel
getChannelDescription - Get the information to display in the yellow and black broadcasting hint
getCurrentChannel - Get the channel number
getCurrentChannelData - Get data for the current channel
getExternalAudioPosition - Used for position of speaker
getListInfo - Get the information to display in the radio list
getOnOffState - Is the radio on/off
getSpatial - Get the ear: -1 left, 0 both, 1 right
getState - Generic get data function
getStates - All states
getVolume - Get the radio volume
isExternalAudio - Is the radio outputting as a speaker
setChannelData
setCurrentChannel
setOnOffState
setSpatial
setState
setVolume
handlePTTDown
handlePTTUp
handleSignalData
openGui
```

Setters (`setVolume`, `setCurrentChannel`, `setState`, `setStateCritical`, ...) are synced: they run on every machine. Keep settings in the radio's data (`getState`/`setState`), not in global variables. Per-machine values that need no syncing, such as whether the radio is transmitting, go in its scratch data (`SCRATCH_GET`/`SCRATCH_SET`).

### Reception

`handleMultipleTransmissions` decides which of the transmissions reaching the radio can be heard. TRE's shared reception logic does it for a radio:

```sqf
params ["_radioId", "", "_radios"];

if !([_radioId] call EFUNC(sys_radio,canUnitReceive)) exitWith { [] };
if (SCRATCH_GET_DEF(_radioId,"PTTDown",false) && {!EGVAR(sys_core,fullDuplex)}) exitWith { [] };

private _channel = [_radioId, "getCurrentChannelData"] call EFUNC(sys_data,dataEvent);
// The squelch of the stored channel
private _channelNumber = [_radioId, "getCurrentChannel"] call EFUNC(sys_data,dataEvent);
private _channels = [_radioId, "getState", "channels"] call EFUNC(sys_data,dataEvent);
private _storedChannel = HASHLIST_SELECT(_channels,_channelNumber);
private _squelch = SQUELCH_BASE + HASH_GET(_storedChannel,"squelch");

[_radioId, _radios, _channel, _squelch] call EFUNC(sys_radio,filterTransmissions)
```

`tre_sys_radio_fnc_filterTransmissions` checks the modulation, the encryption (`TEK`, `trafficRate`), the CTCSS tone, and the interference of other transmissions on the frequency. Then it applies the squelch, and plays the receive sounds. `SQUELCH_BASE` must match the radio's `tre_squelchBase` (`CfgAcreRadios.hpp`), which jamming uses. Full duplex and spectators are handled by the core. Custom crypto or reception goes in this function, before or instead of the call.

## TRE radio properties

Optional `CfgWeapons` properties of the radio item. TRE's own code uses them, so a new radio needs no edits outside its addon:

| Property | Value | Used for |
| -------- | ----- | -------- |
| `tre_soundModel` | radio voice number | Its sound: microphone, voice coding, receiver and loudspeaker (`RadioModel` in `extensions/src/ACRE2Core/RadioVoice.h`) |
| `tre_rxSoundType` | `"Modern"`, `"Civil"`, ... | Its receive beeps |
| `tre_gesture` | `"headset"` | Transmit gesture: hand to the headset; otherwise to the vest |
| `tre_audioPaths[]` | `{"INTAUDIO", "TOPAUDIO"}` | Audio sources of `tre_api_fnc_setRadioAudioSource` |
| `tre_speakerAudioPath`, `tre_headsetAudioPath` | `"INTAUDIO"`, `"TOPAUDIO"` | Loudspeaker and headset audio sources (`tre_api_fnc_setRadioSpeaker`, `tre_api_fnc_isRadioSpeaker`) |
| `tre_channelNameField` | `"name"`, `"label"`, `"description"` | Channel data field that holds the channel name (`tre_api_fnc_setPresetChannelField`) |
| `tre_fastChannelBlock` | 16 | Channel switch keys stay within blocks of this many channels |
| `tre_fastChannelWrap` | 99 | Channel switch keys wrap around at this channel |
| `tre_sidePresets` | 1 | `tre_api_fnc_setupMission` gives each side its preset |
| `tre_racks[]` | `{"ACRE_VRC110"}` | Vehicle racks it can be mounted in |
| `tre_compatibleAntennas[]` | `{"ACRE_243CM_VHF_TNC"}` | Ground spike antennas it can use, besides the antennas that list it |

### Its own sound

The sound of a radio is one of the plugin's radio voices. To give a new radio its own:

1. Add a `RadioModel` in `extensions/src/ACRE2Core/RadioVoice.h`, before `count`. There are 16 slots (4 bits in the voice message), 12 to 15 are free.
2. Add its `RadioCharacter` row in `RadioVoice.cpp` at the same position: microphone band, voice coding, receiver band and hiss, loudspeaker.
3. Set `tre_soundModel` to its number.
4. Build and run the audio lab (`tre_audio_lab test`). It checks that every radio is about as loud as the others; `tre_audio_lab analyze <voice.wav>` prints the levels to tune the last value of the row (trim).

Older plugins play an unknown model as the generic radio.

## Multi-channel radios

A radio can have several receivers that listen at the same time, like the AN/PRC-163's two channels. The core supports it with:

- `tre_receivers = 2;` in `CfgAcreRadios.hpp` (`tre_sys_radio_fnc_receiverCount`).
- `getReceiveChannelData`: channel data of every receiver, `[]` for one that cannot receive. Mode muting uses it to match a transmission to any of the receivers. For independent jammer noise, include the field `receiverAudio` with the reception scratch key, volume gain and ear as a three-element array.
- `getTransmitChannel`: the receiver that is transmitting, -1 when not transmitting. The voice message carries it as `radioId~channel`. On other machines the radio reads it from its scratch data `remoteTxChannel` in `getCurrentChannelData`, so only that receiver's net hears it.
- `handlePTTDown` gets `[receiver index]` from the **Multi-Channel Radio Transmit on Channel 1/2** keys, `[]` from the other transmit keys.
- `handleMultipleTransmissions` calls `filterTransmissions` once per receiver, each with its own key (`"<radioId>#rx<n>"`) and receive sounds `[volume, ear, channel data]`. It returns the hearable transmissions with a route as fifth element, `[volume, ear, label]`, so each one plays in its receiver's ear at its volume.

`addons/sys_prc163` is the reference.

## Checklist

- [ ] Addon builds: `hemtt check`
- [ ] `tools/radio_checker.py` and `tools/radio_stats_checker.py` pass
- [ ] Presets `default` to `default4` on separate frequencies
- [ ] Arsenal stats, with ranges from the propagation test
- [ ] Sound: `tre_soundModel`, its own voice if needed
- [ ] `tre_*` properties: gesture, audio paths, channel name field, racks, antennas
- [ ] Stringtable: English at least, `tools/stringtable_validator.py`
- [ ] Docs: radio page, sidebar, `docs/wiki/class-names.md`
- [ ] Release notes: `.github/release-notes/unreleased.md`

## Components

TRE (from ACRE2) also has a [component system](https://github.com/IDI-Systems/acre2/wiki/Component-System) where components can be added and removed from radios. Antennas are treated as components and must be setup in `radio/CfgAcreRadios.hpp`. Appropriate connectors must also be specified for the radio. Typically radios use either BNC or TNC connectors for the antennas. The components a radio starts with are determined in the `defaultComponents` property.

```
connectors[] = {
    {"Antenna", ACRE_CONNECTOR_BNC},
    {"Audio/Data", ACRE_CONNECTOR_U_283}
};
defaultComponents[] = {
    {0, "ACRE_120CM_VHF_BNC"} // Connector index, Component name
};
```

Antennas themselves are defined in `addons/sys_antenna/CfgAcreComponents.hpp`.


## Create the dialog config

The easiest approach for handling the artwork is to use a layer based system where all artwork is `.paa` files of size 2048x2048. Each control/knob should have its own set of textures with a texture for each state that will be rendered on top of a background image and alongside the other knobs/controls.

### Graphical parts

Typically `RADIOTYPE_RadioDialog.hpp` is used to define the radio dialog. A control should be defined for every graphical element that needs to be displayed and altered. All 'graphical' controls should be the same size and use the same positions/sizes in the config file. If you want to tweak the scale/size of the radio on screen tweak the `NEW_SCALE` macro. This is used to ensure compatibility with multi screen setups. Wide radios should be based off `safeZoneH` and Tall radios should be based off `safeZoneW` (for wide radios see the AN/PRC-117F or AN-PRC77 configs - for tall radios see the AN/PRC-343, AN/PRC-148 or AN/PRC-152 configs.

Typically this should follow this format:
```
BEGIN_CONTROL(CONTROL_GRAPHICAL_PART_NAME, RADIO_RscPicture, 300)
    x=safeZoneX + safeZoneW - NEW_SCALE * SafeZoneH - 1/16 * safeZoneW;
    y=SafeZoneY + SafeZoneH - NEW_SCALE * SafeZoneH + 2/8 * safeZoneW;
    w=NEW_SCALE * SafeZoneH;
    h=NEW_SCALE * SafeZoneH;
    text = "RADIO\data\knobs\CONTROL\PATH_TO_PAA.paa";
END_CONTROL
```

### Clickable controls

A config control should be defined for every clickable area/control but these should be separate of the graphical part of the control which will serve as a background. The clickable part should use a tool tip to indicate it is a clickable area. Typically each clickable control should also have its function script e.g. `fn_onCONTROLPress.sqf`.

```
BEGIN_CONTROL(CONTROL_CLICKABLE_PART_NAME, RADIO_RscButton, 201)
    x=((((0.416-0.543)*(1.15/0.8))+0.5) * SafeZoneH) + SafeZoneY; // This needs tweaking to the correct position
    y=((((0.595-0.5)*(1.15/0.8))+0.5) * SafeZoneH) + SafeZoneY; // This needs tweaking to the correct position
    w=(1.15/0.8)*0.050*SafeZoneH;
    h=(1.15/0.8)*0.050*SafeZoneH;
    text = ""; // This should always be blank
    onMouseButtonUp = QUOTE(_this call FUNC(onCONTROLPress));
    tooltip = "Change channel"; // Tool tip this text
END_CONTROL
```

## Arsenal stats

TRE shows a radio's stats in the ACE Arsenal (as stats, with sorting by range, transmit power and frequency) and in the
Virtual Arsenal (as the tooltip of the radio in its item lists). They come from the radio's `CfgWeapons` class:

```cpp
class CfgWeapons {
    class ACRE_BaseRadio;
    class My_Radio: ACRE_BaseRadio {
        tre_arsenalStats_frequencyMin = 30e6;       // Hz: write MHz as e6, GHz as e9
        tre_arsenalStats_frequencyMax = 87.975e6;   // Hz
        tre_arsenalStats_transmitPowerMin = 500;    // mW, optional: the lowest power it can be set to
        tre_arsenalStats_transmitPower = 5000;      // mW, the highest
        tre_arsenalStats_rackPower = 50000;         // mW, optional: its power in a vehicle rack
        tre_arsenalStats_range[] = {7600, 13100, 5900, 10300}; // m: open ground clear, open max, town clear, town max
        tre_arsenalStats_voice = 0;                 // 0 analog (FM), 1 analog and digital when encrypted, 2 digital
        tre_arsenalStats_modes[] = {"singleChannel"}; // CfgAcreRadioModes it talks in
        tre_arsenalStats_externalSpeaker = 1;       // optional: 1 if it has a loudspeaker
    };
};
```

- **Works with** is worked out from `modes[]` and the frequency band: the radio talks to every other radio that shares
  one of its modes on an overlapping band.
- **Ranges** are a standing soldier talking to another on flat ground, to clear speech and to the receiver's
  sensitivity limit. For TRE's own radios they come from the propagation model: add the radio to the `kRadios` table
  in `extensions/tests/tre_propagation_test.cpp`, give it `tre_arsenalStats_range[] = {0, 0, 0, 0};` and run
  `python tools/radio_stats_checker.py --propagation-test <tre_propagation_test executable> --fix`.
- A stat without data is hidden. Radios that only have the old free-text `tre_arsenalStats_effectiveRange` still show it.

`tools/radio_stats_checker.py` runs in CI and catches unit mix-ups (MHz written as Hz, W written as mW), missing stats
and ranges that no longer match the propagation model.
