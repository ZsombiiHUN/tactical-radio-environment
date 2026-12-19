#include "..\script_component.hpp"
/*
 * Author: TRE contributors
 * Data event setChannelData: replace the preset on both local and remote events.
 *
 * Arguments:
 * 0: Radio ID <STRING>
 * 1: Event <STRING>
 * 2: Event data <ANY>
 * 3: Radio data <HASH>
 *
 * Return Value:
 * None
 *
 * Example:
 * ["ACRE_PRC163_ID_1", "setChannelData", [0, _data]] call tre_sys_data_fnc_dataEvent
 *
 * Public: No
 */

params ["", "", "_eventData", "_radioData"];
_eventData params ["_preset", "_channel"];

private _channels = HASH_GET(_radioData,"channels");
if (_preset >= 0 && {_preset < count _channels}) then {
    HASHLIST_SET(_channels,_preset,_channel);
};
// Explicit nil: ending on an if-then with no value broke the caller (GIAS pre stack size violation)
nil
