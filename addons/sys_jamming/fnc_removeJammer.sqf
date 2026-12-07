#include "script_component.hpp"
/*
 * Author: TRE
 * Removes a jammer (see tre_api_fnc_removeJammer).
 *
 * Arguments:
 * 0: Jammer ID <STRING>
 *
 * Return Value:
 * Removed (false: no such jammer) <BOOL>
 *
 * Example:
 * ["tre_jammer_2_1"] call tre_sys_jamming_fnc_removeJammer
 *
 * Public: No
 */

params [["_id", "", [""]]];

if (_id in GVAR(localJammers)) exitWith {
    GVAR(localJammers) deleteAt _id;
    GVAR(version) = GVAR(version) + 1;
    true
};
if (_id in GVAR(globalJammers)) exitWith {
    [QGVAR(setJammer), [_id, []]] call CBA_fnc_serverEvent;
    true
};

false
