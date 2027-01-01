## Changes
- Servers with many AI, vehicles and crates stutter less: looking after the radios takes much less time, most of all while somebody is in the arsenal (#124).
- Joining a running mission is quicker: the radio data arrives in a fraction of a second instead of several, and the server stutters much less when somebody joins.
- New setting "Starting voice level": how loud you speak at the start of a mission, with an own level for group leaders if you want one.
- New setting "Vehicle radio and intercom bar": show it always, only while you select an intercom network, or never.
- Mission makers: `tre_api_fnc_calculateSignal` gives the signal between two antennas at any position. It takes the same arguments as ACRE2's function.
- Radio signals of several people talking at once are updated one after the other instead of all in the same moment, which evens out the load.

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
- Push-to-talk always stops when you release the key. It could stay on when another stop message for the radio arrived while you held it, for example with two crew members on one rack radio (#183).
- Releasing the Zeus camera or God Mode speech key no longer cuts off what you say on the radio, the intercom or directly (#184).
- Releasing one talk key while you still hold another no longer ends your transmission: you go back to the radio or intercom you still hold (#191).
- PRC-163: a transmission on the other channel than the focused one no longer jumps to the focused channel when a listener changes a channel (#185).
- Rack and shared radios: pressing push-to-talk again quickly after a transmission works (#195).
- Voices no longer go silent when your sound output changes from surround to stereo while TeamSpeak runs (#192).
- Direct speech is heard the first time after you keyed a radio with a muted microphone (#208).
