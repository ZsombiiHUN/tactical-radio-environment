---
title: Zeus
---

TRE adds modules for the Zeus under **Modules → TRE**. They work without other mods. [Radio Jammer](../frameworks/radio-jamming.md#zeus-module) has its own page.

The server accepts them only from a Zeus or a logged-in admin.

## Radio Setup

Hands out radios and tunes them. Place the module on a player, a vehicle with players, or the ground (everybody).

![The Radio Setup window](../../images/zeus/radio-setup.jpg)

**Who:** choose a player, their group, the players you selected in Zeus, a side or everybody. The list shows who that is and which radios they carry; hover over a name to see the channels. Click, `Ctrl`+click or `Shift`+click in the list to choose players yourself.

**Radios:** up to four, each with:

- The **radio** and **who gets it**: everybody, only group leaders, or everybody but leaders.
- The **channel**. The fields fit the radio: channel and block (AN/PRC-343), M1 and M2 (AN/PRC-163), MHz and kHz (AN/PRC-77, SEM 70). Radios with presets show the channel names and frequencies the chosen side uses.
- **Own per group**: the first group gets the channel you chose, the next group the one after it, and so on, in the order of the group names. Not for radios tuned by frequency.
- The **ear**. The AN/PRC-163 can have M1 in the left ear and M2 in the right one.
- A **channel name** the radio shows (AN/PRC-117F, 148, 152 and 163). Empty leaves the name as it is.

**How:**

| Choice | What happens |
| --- | --- |
| Give missing radios and tune them | Players keep their radios and get the ones they lack |
| Only tune radios they already carry | Nobody gets a new radio |
| Replace all their radios | Carried radios are removed first. Vehicle radios stay |

- **Keep for respawns and players who join later** applies the setup again three seconds after a respawn and when somebody joins. For a group or side it also counts for new players in it. **Stop all kept setups** ends this.
- **Talk keys in this order** puts the first radio on the first talk key, and so on.
- **Template** loads a ready-made setup or one of your own. Your templates are saved in your Arma profile, so you have them on every server.
- **Copy radios of the chosen player** fills in what that player carries.

If a radio does not fit in somebody's inventory, you and the player get a message.

## Radio Check

Place it on a player or a vehicle with players to see why they cannot hear or be heard: whether TeamSpeak is connected, each radio with its channel, volume and talk key, and whether their headset is lowered, they are in spectator voice, or a radio is still waiting for its ID. For single transmissions, use the [radio report](radio-report.md).

![The Radio Check window](../../images/zeus/radio-check.jpg)

## Vehicle Radio

Place it on a vehicle and choose a radio: the vehicle gets a rack with it that everybody inside can use.

![The Vehicle Radio window](../../images/zeus/vehicle-radio.jpg)

## Mission makers

A mission that whitelists remote execution (`CfgRemoteExec` with `mode = 1`) has to allow `tre_sys_radiosetup_fnc_serverRequest` with `allowedTargets = 2`, and with `allowedTargets = 1`: `tre_sys_radiosetup_fnc_applySetup`, `_sendCheck`, `_showCheck`, `_sendPresets`, `_takePresets` and `_showResult`.
