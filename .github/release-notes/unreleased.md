## Changes
- New setting "Starting voice level": how loud you speak at the start of a mission, with an own level for group leaders if you want one.
- New setting "Vehicle radio and intercom bar": show it always, only while you select an intercom network, or never.
- Mission makers: `tre_api_fnc_calculateSignal` gives the signal between two antennas at any position. It takes the same arguments as ACRE2's function.
- Radio signals of several people talking at once are updated one after the other instead of all in the same moment, which evens out the load.

## Fixes
- Spearhead 1944: tanks other than the command versions have their radios again (M10, M18, Sherman, Panzer III to VI, Nashorn, StuG III, Jagdpanther).
- A signal result that arrives after a transmission has ended no longer ends up in the next one.
- Calls to the extension from scheduled scripts of missions and other mods can no longer lose their answer.
- The OE-254 transit bag lies on the ground instead of floating above it when it is placed in the editor.
