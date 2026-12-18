---
title: AN/PRC-163
---

The AN/PRC-163 (L3Harris Falcon IV) is a two-channel handheld: two independent receiver/transmitters (R/T) in one radio. In TRE you listen to two nets at once, each in its own ear and at its own volume, and transmit on either of them.

## Channels

The radio has two channels, **M1** and **M2**. Each one has its own:

- preset (1-99) and preset selector position (FP, 1-15)
- volume
- ear: both, right or left

The panel controls the channel **in focus**. M1 has focus when the radio is new. The TRE radio list, the channel switch keys and the API (`tre_api_fnc_setRadioChannel` and the rest) also act on the channel in focus.

Both channels receive at the same time. A transmission plays in the ear and at the volume of the channel that hears it. When both channels are on the same net, you hear it once, on the channel in focus.

### Frequency bands

Channel M1 covers 30-88, 118-174 and 225-512 MHz. M2 covers 225-450 MHz. The real radio's L/S band (1.3-2.6 GHz) is not modeled: TRE's antennas end at about 512 MHz.

By default, both channels can use any preset, so M2 also works on the default VHF nets. The server setting **AN/PRC-163 band limits** (CBA settings, *TRE*) enforces the bands. With it on, a channel cannot receive or transmit outside its band, and the display shows `BAND`.

## Basic Use

### Transmitting

- The usual transmit keys transmit on the channel in focus.
- **Multi-Channel Radio Transmit on Channel 1** and **... on Channel 2** transmit on M1 or M2 of the active radio, whatever the focus. Both keys are unbound by default: set them in the CBA keybinds, *TRE*.

On a single-channel radio, the Channel 1 key transmits as usual and the Channel 2 key does nothing. While you transmit, neither channel receives (unless the server allows full duplex).

### Panel

| Control | Left click | Right click |
| ------- | ---------- | ----------- |
| Volume knob | Volume up; turns the radio on | Volume down; turns the radio off at the lowest step |
| Preset selector | Next position: FP, 1-15 | Previous position |
| M1 / M2 | Focus channel 1 / 2 | |
| Display | Ear of the channel in focus: both, right, left | Loudspeaker on/off |
| + / - | Next / previous preset (FP only) | |
| 0-9, ENT | Enter a preset number and confirm it (FP only) | |
| CLR | Clear the entry | |

With the preset selector at FP (front panel), you choose any preset with + / - or by typing its number. Selector positions 1-15 recall presets 1-15 directly.

### Display

```
XB:OFF   M1   14:05          channel in focus, time
B VOL |||||  VULOS           ear (B, R, L), volume
1-FMLOSVOC  59.375           preset, name, receive frequency (MHz)
LOS   VOC   FM   RX          clear (LOS) or secure (SEC), modulation, status
M2  02  59.500 --            the other channel: preset, frequency, status
FP   HDST                    selector (FP, PRE n) or preset entry, headset or loudspeaker
```

Status: `TX` transmitting, `RX` receiving, `BAND` outside the channel's band, `--` idle.

## Mission Editor Reference

### Adding radio to unit/object cargo inventory space

**Class name: `ACRE_PRC163`**

Can be added using the following methods.

**To a unit's inventory:**

- unit [addItem](https://community.bistudio.com/wiki/addItem){:target="_blank"} "ACRE_PRC163";
- unit [addItemToVest](https://community.bistudio.com/wiki/addItemToVest){:target="_blank"} "ACRE_PRC163";
- unit [addItemToUniform](https://community.bistudio.com/wiki/addItemToUniform){:target="_blank"} "ACRE_PRC163";
- unit [addItemToBackpack](https://community.bistudio.com/wiki/addItemToBackpack){:target="_blank"} "ACRE_PRC163";

**To an object's cargo inventory:**

- object [addItemCargo](https://community.bistudio.com/wiki/addItemCargo){:target="_blank"} ["ACRE_PRC163",1];
- object [addItemCargoGlobal](https://community.bistudio.com/wiki/addItemCargoGlobal){:target="_blank"} ["ACRE_PRC163",1];

### Presets

The 99 presets use the AN/PRC-152's frequency plan. Preset *n* of the AN/PRC-163 and preset *n* of an AN/PRC-152 or AN/PRC-148 are on the same net. The side presets of `tre_api_fnc_setupMission` (`default2` to `default4`) apply to it as well.

### Channel Preset Data Fields

The same fields as the AN/PRC-152. `tre_api_fnc_setPresetChannelField` with the field `name` sets `description`.

| Field name | Description |
| -------- | -------- |
| frequencyTX | Transmit frequency (MHz) |
| frequencyRX | Receive frequency (MHz) |
| power | Transmit power (mW) |
| encryption | 1: secure (vocoder) |
| channelMode | `BASIC` |
| description | Preset name |
| CTCSSTx | Transmit tone (Hz) |
| CTCSSRx | Receive tone (Hz), 0: none |
| modulation | `FM`, `NB`, `AM` |
| TEK | Encryption key |
| trafficRate | Traffic rate (kbps) |
| syncLength | Sync length |
| squelch | Squelch (dB above the base level) |
| rxOnly | Receive only |
