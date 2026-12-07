#include "script_component.hpp"
/*
 * Author: TRE
 * Switches a jammer on or off (see tre_api_fnc_setJammerState).
 *
 * Arguments:
 * 0: Jammer ID <STRING>
 * 1: On <BOOL>
 *
 * Return Value:
 * Done (false: no such jammer) <BOOL>
 *
 * Example:
 * ["tre_jammer_2_1", false] call tre_sys_jamming_fnc_setJammerState
 *
 * Public: No
 */

params [["_id", "", [""]], ["_on", true, [true]]];

private _entry = GVAR(localJammers) get _id;
if (!isNil "_entry") exitWith {
    _entry set [JAMMER_ON, _on];
    GVAR(version) = GVAR(version) + 1;
    true
};

_entry = GVAR(globalJammers) get _id;
if (!isNil "_entry") exitWith {
    _entry = +_entry;
    _entry set [JAMMER_ON, _on];
    [QGVAR(setJammer), [_id, _entry]] call CBA_fnc_serverEvent;
    true
};

false
