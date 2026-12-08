#include "script_component.hpp"
/*
 * Author: TRE
 * Server: forgets what it kept about a global jammer that was removed (owner, Eden module) and clears the jammer ID
 * the Eden and Zeus modules stored, so they do not point at a jammer that is gone.
 *
 * Arguments:
 * 0: Jammer ID <STRING>
 * 1: Jammer entry <ARRAY>
 *
 * Return Value:
 * None
 *
 * Example:
 * ["tre_jammer_2_1_123456", _entry] call tre_sys_jamming_fnc_serverForget
 *
 * Public: No
 */

params ["_id", "_entry"];

GVAR(owners) deleteAt _id;

private _module = GVAR(modules) getOrDefault [_id, objNull];
GVAR(modules) deleteAt _id;
if (!isNull _module) then {
    _module setVariable [QGVAR(jammerIds), (_module getVariable [QGVAR(jammerIds), []]) - [_id], true];
};

private _object = _entry select JAMMER_OBJECT;
if (!isNull _object && {(_object getVariable [QGVAR(jammerId), ""]) == _id}) then {
    _object setVariable [QGVAR(jammerId), nil, true];
};
