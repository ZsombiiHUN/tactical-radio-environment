#include "..\script_component.hpp"
/*
 * Author: ACRE2Team
 * Data event setChannelData: replaces the data of one channel, on the machine that sends it and on all others.
 *
 * Arguments:
 * 0: Radio ID <STRING>
 * 1: Event (setChannelData) <STRING>
 * 2: [channel number (0-based), channel data] <ARRAY>
 * 3: Radio data <HASH>
 *
 * Return Value:
 * None
 *
 * Example:
 * ["ACRE_PRC117F_ID_1", "setChannelData", [0, _channel]] call tre_sys_data_fnc_dataEvent
 *
 * Public: No
 */

params ["", "", "_eventData", "_radioData"];
_eventData params ["_index", "_channel"];

private _channels = HASH_GET(_radioData,"channels");
if (_index >= 0 && {_index < count _channels}) then {
    HASHLIST_SET(_channels,_index,_channel);
};
// Explicit nil: ending on an if-then with no value broke the caller (GIAS pre stack size violation)
nil
