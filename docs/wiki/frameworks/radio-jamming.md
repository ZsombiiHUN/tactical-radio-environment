---
title: Radio Jamming
---

TRE has radio jammers: a vehicle, a backpack carrier, a radio tower or any object that makes radios near it unusable on its band.

## What players hear

- **Analog channels** (plain, unencrypted) fill with hiss and clicks until voices are lost. Near a strong jammer the noise opens the radio's squelch even when nobody transmits, so the radio hisses constantly: that is the "you are being jammed" tell. Raising the squelch silences it, but also cuts weak friendly stations.
- **Digital channels** (encrypted) stay clean for longer, then break into robotic dropouts and go silent.
- Radios tuned **outside the jammer's band** are not affected at all.

## How it works

A jammer's signal reaches each receiver through the same propagation model as radio signals, so distance, terrain, buildings and trees count: a hill between you and the jammer protects you. The jamming raises the receiver's noise floor, and the wanted signal is judged against that raised floor (the jamming-to-signal ratio). There is no fixed jam radius.

Rule of thumb for the default tower jammer (2 kW, 30-88 MHz barrage): a link still works while the other station is closer than **k x the listener's distance to the jammer**.

| Radio | k |
|---|---|
| Handheld (AN/PRC-152, 5 W) | about 0.2 |
| Manpack (AN/PRC-117F, 20 W) | about 0.35 |
| Vehicle radio with a roof antenna | about 0.6 |

So 1 km from the tower a handheld only reaches about 200 m. A bigger radio helps, but does not beat the jammer: ground waves fall off with the 4th power of distance, so 16 times the power only doubles k.

A **barrage** jammer spreads its power over its whole band, so a narrower band jams each channel harder. A jammer with a band narrower than one channel (25 kHz) is a **spot** jammer on one frequency: changing frequency defeats it.

Jamming acts on the **listener**: it is computed on each player's machine for the jammers near them (up to the cut-off distance, 5 km by default; jammers fade out over the last 20 %).

**Counter-play:** change to a frequency outside the jammed band, move behind terrain, move away, or find and destroy the jammer (a destroyed jammer is off).

## Eden module

**Systems → TRE → Radio Jammer.** Synchronise it to objects to put a jammer on each of them, or leave it unsynchronised to make the module itself the jammer. Settings: power (W), band (MHz), the side it does not affect, antenna height, and whether it starts on.

## Zeus module

**Modules → TRE → Radio Jammer**, placed on an object, adds a jammer to it; placed on an object that already has one, removes it. With [Zeus Enhanced](https://steamcommunity.com/sharedfiles/filedetails/?id=1779063631) loaded, a dialog asks for power, band and the side that is not affected; without it the default tower jammer is used.

## Scripting

```sqf
// A tower jammer (2 kW, 30-88 MHz) that spares the side of whoever is in it (nobody, for an empty tower)
private _id = [tower1] call tre_api_fnc_addJammer;

// An electronic warfare truck: 500 W over 30-512 MHz, its crew's side unaffected
private _truckJammer = [ewTruck, 500, [30, 512]] call tre_api_fnc_addJammer;

// A spot jammer on 45.5 MHz that jams everyone
[jammerBox, 200, [45.49, 45.51], []] call tre_api_fnc_addJammer;

// Only on this machine (for per-client logic), not shared with others
[nearestTower, 2000, [30, 88], [resistance], false] call tre_api_fnc_addJammer;

[_id, false] call tre_api_fnc_setJammerState; // off
[_id, true] call tre_api_fnc_setJammerState;  // on
[_id] call tre_api_fnc_removeJammer;
```

`tre_api_fnc_addJammer` arguments:

0. Object the jammer is on.
1. Power in W (default 2000).
2. Band `[lowest, highest]` in MHz (default `[30, 88]`).
3. Sides it does not affect, or `-1` for the side of the object's crew or carrier (default `-1`).
4. Global: on every machine, joining players included (`true`, default), or only on this machine (`false`).
5. Antenna height above the top of the object in m (`-1`, default: 1 m).
6. On (default `true`).

Jamming is applied after the signal calculation, also after a [custom signal function](custom-signal-processing), so a mission's own signal function and TRE's jammers stack.

## Server settings

**Options → Addon Options → TRE → Jamming**: jamming on/off, jammer strength, cut-off distance, whether jammers affect every side (realistic) or spare the sides they were given, and the range each kind of radio keeps under jamming (handheld, manpack, vehicle).
