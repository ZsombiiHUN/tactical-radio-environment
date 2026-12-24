#include "script_component.hpp"
/*
 * Author: TRE
 * Removes an antenna mast and hands its backpack to the unit that packed it. Server event.
 *
 * Arguments:
 * 0: Unit <OBJECT>
 * 1: Mast <OBJECT>
 *
 * Return Value:
 * None
 *
 * Example:
 * [_unit, _mast] call tre_sys_gsa_fnc_packMastServer
 *
 * Public: No
 */

params ["_unit", "_mast"];

if (!alive _mast || {_mast getVariable [QGVAR(packed), false]}) exitWith {};
private _backpack = getText (configOf _mast >> QGVAR(backpack));
if (_backpack == "") exitWith { ERROR_1("%1 has no backpack class",typeOf _mast); };
_mast setVariable [QGVAR(packed), true];

private _radioId = _mast getVariable [QGVAR(connectedRadio), ""];
if (_radioId != "") then {
    [_mast, _unit, _radioId] call FUNC(disconnectServer);
};

private _position = getPosASL _mast;
deleteVehicle _mast;
[QGVAR(receiveMast), [_unit, _backpack, _position], _unit] call CBA_fnc_targetEvent;
