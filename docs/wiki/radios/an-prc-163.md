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

Use the softkeys below the display to choose M1 or M2. Each receiver remembers its own FP (front panel) preset. Positions 1?15 recall fixed preset numbers. Returning to FP restores the last front panel selection.

| Control | Outside menus | In menus |
| --- | --- | --- |
| Volume knob | Click to turn on or raise volume. Right-click to lower volume or switch off at the lowest step. | Same |
| Preset selector | Click to advance from FP through 1?15. Right-click to go back. | Same |
| Left / right softkey | Focus M1 / M2 | Back without saving / select |
| 0 | Cycle HOME, FREQ and GPS/TIME | Digit or space |
| 1 CALL | NOT AVAILABLE | Digit or ABC |
| 2 LT | Cycle backlight off, low and high | Digit or DEF |
| 3 MODE | Toggle plain (PT) and secure (CT) | Digit or GHI |
| 4 SQL | Toggle squelch between zero and the previous positive setting (default 3 dB) | Digit or JKL |
| 5 ZERO | Confirm with ENT or cancel with CLR | Digit or MNO |
| 6 / 9 | Next / previous preset in FP | Up / down in lists, digits or PQR / YZ? in editors |
| 7 OPT | Open options | Digit or STU |
| 8 PGM | Program a preset | Digit or VWX |
| + / ? | Next / previous preset in FP | Cycle choices, insert a decimal point (+) or use RX for TX (?) |
| ENT | In FP, open GO TO PRESET, enter 1?99 and press ENT | Select or save |
| CLR | Clear message | Delete a character or go back |

ZERO erases the keys: KEY shows -- and the display shows ZEROIZED. Secure (CT) presets can no longer send or receive anything until you enter a key again in 8 PGM, KEY. Plain (PT) presets keep working. ZERO stays through power off, like on the real radio.

Backlight, local or UTC time, the keypad lock and ZERO are stored in the radio. They stay with it when you drop it or hand it to someone else.

### Display pages

- **HOME** highlights the selected tab. The other receiver and the unused mission module (MM) are hatched. The volume bar and ear (B, L or R) belong to the selected receiver. The arrow and meter show transmit or received signal strength. KEY shows the TEK number in CT. XB stays off and the battery stays full.
- **FREQ** shows each preset number, RX and TX in MHz, transmit power in mW and squelch status.
- **GPS/TIME** shows your map grid and local or UTC time. The radio takes the time from the mission clock. UTC is mission time minus the map's time zone, which is worked out from the map's longitude (15 degrees per hour).

### Options and programming

Press **7 OPT**. Move with 6 / 9, press ENT to open an item, choose with + / ? and confirm with ENT.

- **AUDIO** sets the focused ear and the radio loudspeaker.
- **TX POWER** changes the active preset to 250 mW, 1 W, 2 W or 5 W.
- **DISPLAY** sets backlight and 24-hour local or UTC time.
- **LOCK KEYPAD** leaves the knobs, softkeys and PTT available. Press **CLR then ENT** to unlock.
- **BAND LIMITS** shows the server setting. **SYSTEM INFO** shows the TRE version and radio ID.

Press **8 PGM**, enter a preset number and press ENT. Presets are shared by both receivers. Each field saves separately with ENT. The left softkey cancels the edit. After an error, press ENT or CLR to retry.

- **NAME** accepts up to ten characters. Tap repeatedly to cycle through the printed letters and digit. Pause for 0.8 seconds between characters on the same key.
- **RX FREQ / TX FREQ** accept 30?512 MHz. With the band limits setting on, only the bands of the focused receiver. For 230.5 MHz enter 230+5. Choosing USE RX copies the current RX frequency.
- **MODULATION** selects FM, NB or AM. **ENCRYPTION** selects PT or CT. **KEY** accepts TEK 1?99.
- **CTCSS TX / RX** accept 67?254.1 Hz or zero for none. **SQUELCH** accepts 0?116 dB above the base level.
- **RX ONLY** disables transmission on that preset. **TX POWER** has the same choices as OPT.

### Fitting the panel to a new render

Edit `addons/sys_prc163/gui/panelLayout.hpp`. Set `PANEL_FACE` first. Each `PANEL_BOX` gives left, top, width and height in panel units relative to screen centre. For a face at (X, Y) with size W x H and an image of w x h pixels, convert a pixel rectangle (x, y, a, b) to (X + W * x/w, Y + H * y/h, W * a/w, H * b/h).

Use that conversion for each key, softkey and knob. Put the glass origin and size into `LCD_RECT`, keeping its 160 x 96 grid. The named line and bar macros use grid coordinates. Check the corners of the glass, both knob directions and each hit area in game at different UI scales.

### Display font

The display uses two fonts from `sys_fonts`, both Terminus converted with FontToTGA, with one bitmap per pixel height so Arma picks a sharp size for any screen instead of scaling one. `TRE_LCD` (Terminus Bold, 6 to 32 px) is used at `LCD_SMALL` for status and labels. `TRE_LCD_Thin` (Terminus regular, 12 to 32 px) is used at `LCD_LARGE` for the preset row and the TYPE/TRF/MOD/CHAN/KEY values, which are thin on the real radio. Text is left-aligned in fixed columns; a small-size character is about 4.2 grid units wide.

### Display look

The glass is drawn in layers so it reads as an LCD rather than text on a picture:

- `data\lcd_ca.paa`: silver-grey transflective glass with uneven backlight, darker corners, light grain and a soft glare. The frames and battery are drawn on it with a faint offset shadow. The backlight setting tints this layer.
- Text and bars use dark grey, slightly see-through ink (`0.07, 0.08, 0.075, 0.9`) with a faint drop shadow, because on a real LCD the pixels sit above the reflector.
- `data\lcd_grid_ca.paa`: faint gaps between the 160 by 96 pixels, drawn over everything and dimmed with the backlight.
- `data\hatch_ca.paa`: the hatch box between VULOS and PT on the tab not in focus, and after MM.
- `data\dir_tx_ca.paa` / `data\dir_rx_ca.paa`: the transmit/receive arrows next to the preset name.

The textures are drawn by `make_lcd.py`, kept with the PRC-163 reference material outside the repository.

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

### Channel names

Set the names in `init.sqf`, so they run on the server and on every player's machine:

```sqf
{
    ["ACRE_PRC163", _x, 1, "name", "EMERGENCY"] call tre_api_fnc_setPresetChannelField;
    ["ACRE_PRC163", _x, 2, "name", "OVERLORD"] call tre_api_fnc_setPresetChannelField;
    ["ACRE_PRC163", _x, 3, "name", "HIGHER"] call tre_api_fnc_setPresetChannelField;
} forEach ["default", "default2", "default3", "default4"];
```

Name all four presets when the mission gives each side its own (`tre_api_fnc_setupMission` or the Basic Mission Setup module). Names set only on `default` do not show on a side that uses another preset, and names set only on one machine are lost when the radio data comes from the server.

To put M1 and M2 on different presets: `[["ACRE_PRC163", [1, 3]]] call tre_api_fnc_setupRadios;`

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
