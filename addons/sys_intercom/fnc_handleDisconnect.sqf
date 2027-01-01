#include "script_component.hpp"
/*
 * Author: TRE
 * Frees what a leaving player was using: ends their intercom broadcast and hands back the infantry phone. Runs on the
 * server. The unit itself can stay in the mission as an AI soldier.
 *
 * Arguments:
 * 0: Unit of the leaving player <OBJECT>
 *
 * Return Value:
 * None
 *
 * Example:
 * [_unit] call tre_sys_intercom_fnc_handleDisconnect
 *
 * Public: No
 */

params ["_unit"];

if (isNull _unit) exitWith {};

{
    private _vehicle = _x;
    private _broadcasting = _vehicle getVariable [QGVAR(broadcasting), []];
    if (_broadcasting findIf {(_x select 0) && {(_x select 1) == _unit}} != -1) then {
        _broadcasting = _broadcasting apply {[_x, [false, objNull]] select ((_x select 1) == _unit)};
        _vehicle setVariable [QGVAR(broadcasting), _broadcasting, true];
    };

    if ((_vehicle getVariable [QGVAR(unitInfantryPhone), [objNull]]) select 0 == _unit) then {
        _vehicle setVariable [QGVAR(unitInfantryPhone), nil, true];
        _unit setVariable [QGVAR(vehicleInfantryPhone), nil, true];
    };
} forEach vehicles;

if (_unit getVariable [QGVAR(intercomPTT), false]) then {
    _unit setVariable [QGVAR(intercomPTT), false, true];
};
