## Changes
- Servers with many AI, vehicles and crates stutter less: looking after the radios takes much less time, most of all while somebody is in the arsenal (#124).
- Joining a running mission is quicker: the radio data arrives in a fraction of a second instead of several, and the server stutters much less when somebody joins.
- New setting "Starting voice level": how loud you speak at the start of a mission, with an own level for group leaders if you want one.
- New setting "Vehicle radio and intercom bar": show it always, only while you select an intercom network, or never.
- Mission makers: `tre_api_fnc_calculateSignal` gives the signal between two antennas at any position. It takes the same arguments as ACRE2's function.
- Radio signals of several people talking at once are updated one after the other instead of all in the same moment, which evens out the load.
- The AN/PRC-163 has a new look: new 3D model, panel picture and icon after photos of the real radio, and a redrawn display that stays sharp at every interface size. The menus show the stored values, and choices are a list you can walk through with 6 and 9. The volume and preset knobs on the panel turn when you click them.
- New: RB-2 rescue beacon. One knob as on the real AN/URT-44: homing signal on 121.5 and 243 MHz, a satellite message that puts your position on your side's map, or both.
- New: DF-2 homing receiver, held like a pistol. Turn for the strongest signal, then hold the trigger and turn for the weakest one: that is the exact direction. Buildings throw signals back, jammers pull the needle. It finds beacons of every side.
- New: RJ-1 soldier-worn jammer, 10 W, with five bands set by the mission.
- New Zeus module "Rescue Beacon": put a beacon on a pilot, a helicopter, a crate or the ground while the mission runs. With Zeus Enhanced you choose frequency, power and a weak battery or one that runs out.
- Mission makers: `tre_api_fnc_addBeacon`, `tre_api_fnc_setBeaconState`, `tre_api_fnc_removeBeacon` and `tre_api_fnc_setBeaconBattery` turn any object into a beacon.

## Fixes
- A player's radio gets its own ID when a crate or vehicle has a radio with the same one. Before, the two kept sharing their channel and settings.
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
