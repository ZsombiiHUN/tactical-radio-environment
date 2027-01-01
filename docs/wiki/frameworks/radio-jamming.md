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

Jamming acts on the **listener**: it is computed on each player's machine for the jammers near them (up to the cut-off distance, 5 km by default, measured straight between the antennas; over the last 20 % jammers fade out to far below any radio's noise floor, so nothing changes audibly at the cut-off). The listener's side is the side of whoever holds the radio, so AI radios on a server or headless client are spared by their own side's jammers too.

**Counter-play:** change to a frequency outside the jammed band, move behind terrain, move away, or find and destroy the jammer (a destroyed jammer is off).

## RJ-1 soldier-worn jammer

`TRE_SoldierJammer` is a 10 W jammer one soldier carries in the vest or backpack. Like the real ones it has no screen, only knobs and lamps. Open it from the scroll menu, the inventory (right-click), ACE self-interaction or a key under **Configure Addons → TRE**.

- **OFF / STBY / JAM** switch and a preset knob, 1 to 5: left-click for the next position, right-click for the one before. The tooltip of the preset knob shows its band.
- Lamps: **PWR** is on, **TX** blinks while it jams, **FAULT** means the mission has no usable band in this preset, or jamming is off on the server.
- It spares the side of its carrier, like other carried jammers, unless the server lets jammers affect every side.
- It stops when the carrier drops it, dies or leaves, and goes on while they are unconscious.

The mission sets the five bands under **Addon Options → TRE → Jamming** (**RJ-1 preset 1** to **5**), as `30-88`. Default: 30-88, 118-174, 225-400, 400-512 and 30-512 MHz. Its antennas cover 30 to 512 MHz, so it cannot reach the AN/PRC-343 (2.4 GHz). The 10 W are spread over the band: give a preset a narrow band when it shall reach further.

The setting for who may add jammers does not apply to it, because a player can only choose between the mission's presets and has to carry the item. Missions that whitelist remote execution have to allow `tre_sys_jamming_fnc_soldierRequest` with `allowedTargets = 2`.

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
1. Power in W, 1 to 100000 (default 2000).
2. Band `[lowest, highest]` in MHz, within 1 to 10000 (default `[30, 88]`).
3. Sides it does not affect, or `-1` for the side of whoever is in the object or carries it (default `-1`). With `-1` the jammer follows its owner: a captured jammer spares its captors; an abandoned one keeps sparing the last side seen with it.
4. Global: on every machine, joining players included (`true`, default), or only on this machine (`false`).
5. Antenna height above the top of the object in m, 0 to 200 (`-1`, default: 1 m).
6. On (default `true`).

Bad arguments give `""` and an error in the RPT.

### Multiplayer

Global jammers live on the server. A client's new jammer is checked again there, and only the client that added it, the server (its scripts and the Eden module), a logged-in admin or a Zeus can switch it off or remove it. On a client, `tre_api_fnc_removeJammer` and `tre_api_fnc_setJammerState` return `true` once the request is sent; the change shows up when the server publishes the list. `tre_api_fnc_addJammer` on a client returns the new ID straight away too; if the server refuses the jammer (a bad value, the server setting below, 32 jammers owned already, too many requests), the reason is logged in the client's RPT as well as the server's. A client can own up to 32 global jammers.

Clients reach the server through `remoteExecCall` of `tre_sys_jamming_fnc_serverRequest`. A mission that whitelists remote execution in its `description.ext` (`CfgRemoteExec`) has to allow that function with `allowedTargets = 2`, or clients cannot add global jammers (server scripts, the Eden module and local jammers are not affected). To see refusals on the client it also needs `tre_sys_jamming_fnc_requestRefused` with `allowedTargets = 1`.

Jamming is applied after the signal calculation, also after a [custom signal function](custom-signal-processing), so a mission's own signal function and TRE's jammers stack.

## Server settings

**Options → Addon Options → TRE → Jamming**: jamming on/off, jammer strength, cut-off distance, whether jammers affect every side (realistic) or spare the sides they were given, the range each kind of radio keeps under jamming (handheld, manpack, vehicle), and which players may add jammers from their own machine (the Zeus module and client scripts): anyone (default), only a Zeus or a logged-in admin, or nobody (then only the server, its scripts and the Eden module add jammers).
