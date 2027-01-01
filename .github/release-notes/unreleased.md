## Changes
- Servers with many AI, vehicles and crates stutter less: looking after the radios takes much less time, most of all while somebody is in the arsenal (#124).
- Joining a running mission is quicker: the radio data arrives in a fraction of a second instead of several, and the server stutters much less when somebody joins.
- New setting "Starting voice level": how loud you speak at the start of a mission, with an own level for group leaders if you want one.
- New setting "Vehicle radio and intercom bar": show it always, only while you select an intercom network, or never.
- Mission makers: `tre_api_fnc_calculateSignal` gives the signal between two antennas at any position. It takes the same arguments as ACRE2's function.
- Radio signals of several people talking at once are updated one after the other instead of all in the same moment, which evens out the load.

## Fixes
- A player's radio gets its own ID when a crate or vehicle has a radio with the same one. Before, the two kept sharing their channel and settings.
- AN/PRC-163: a zeroized radio no longer hears secure traffic (#186). PGM accepts every frequency the radio works on, such as those of its default4 preset (#220).
- Changing the ear of a radio no longer jumps back and forth on servers: other players' games sent the change again (#194).
- SEM 70: in a SEM 90 rack it transmits with the power of the rack (#200), and the display shows the network ID of the selected memory slot (#201).
- AN/PRC-148: the power follows the rack the radio is put in (#202), the radio finishes starting when its window is closed (#203), 6.25 kHz steps work on all frequencies, and a refused frequency changes nothing (#216).
- AN/PRC-152: receive-only frequencies (#204) and preset names entered under GENERAL CONFIG (#205) are saved. COMSEC NONE keeps the key number (#219).
- AN/PRC-117F: ACTIVE IN LIST and the PA mode are saved (#205), and a power level is only saved with ENT (#219).
- AN/PRC-152 and AN/PRC-117F: they hear again after changing to a receive-only channel while talking (#218), and refuse preset numbers outside the limits (#219).
- SEM 52 SL: the radio stays on when its window is closed right after switching it on (#217).
- Spearhead 1944: tanks other than the command versions have their radios again (M10, M18, Sherman, Panzer III to VI, Nashorn, StuG III, Jagdpanther).
- Mission music stays off the radio when the mission has removed all music event handlers, or when the track started before TRE did (#171).
- Ground spike antennas and the antenna mast: the cable is removed for the player who connected it, also when the radio is in a vehicle rack or was lost. The host of a game no longer loses their own cable or infantry phone wire when another player's antenna disconnects (#170).
- No more "No entry ... CfgModels/default.sections" messages when radios are loaded together with maps or mods that bring an incomplete model config, such as Yulakia (#166).
- A signal result that arrives after a transmission has ended no longer ends up in the next one.
- Calls to the extension from scheduled scripts of missions and other mods can no longer lose their answer.
- A radio from a saved loadout no longer ends up dead, with a white screen and no push-to-talk, when the server hands out the same radio ID again.
- Vehicle racks no longer stay without a working radio when a mission adds a rack or mounts a radio while another player is in the vehicle, or when the player who got in gets out again or leaves the server right away.
- Two players who get into a vehicle at the same moment no longer give it every rack twice.
- Radio IDs are free again when a radio is gone, or the player respawned or left, before the server answered. They used to stay in use until the mission ended.
