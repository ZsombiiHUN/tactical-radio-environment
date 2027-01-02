#include "script_component.hpp"
/*
 * Author: TRE
 * Zeus: takes the presets a side uses (fnc_sendPresets) and shows their channel names and frequencies in the setup window.
 *
 * Arguments:
 * 0: Side <SIDE>
 * 1: [radio class, preset] of each radio <ARRAY>
 *
 * Return Value:
 * None
 *
 * Example:
 * [west, [["ACRE_PRC152", "default3"]]] call tre_sys_radiosetup_fnc_takePresets
 *
 * Public: No
 */

params [["_side", sideUnknown, [west]], ["_presets", [], [[]]]];

if (isNull SETUP_DISPLAY) exitWith {};
GVAR(sidePresets) set [str _side, createHashMapFromArray _presets];
for "_row" from 0 to MAX_ROWS - 1 do {[_row] call FUNC(fillRow)};
nil
