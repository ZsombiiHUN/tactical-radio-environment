#include "script_component.hpp"
/*
 * Author: TRE
 * Removes a ground spike antenna and hands its item to the unit that picked it up. Server event.
 *
 * Arguments:
 * 0: Unit <OBJECT>
 * 1: Ground Spike Antenna <OBJECT>
 *
 * Return Value:
 * None
 *
 * Example:
 * [_unit, _gsa] call tre_sys_gsa_fnc_pickUpServer
 *
 * Public: No
 */

params ["_unit", "_gsa"];

// A deleted antenna can still be there for a moment
private _item = [_gsa] call FUNC(getGsaItem);
if (_item == "" || {_gsa getVariable [QGVAR(packed), false]}) exitWith {};
_gsa setVariable [QGVAR(packed), true];

private _radioId = _gsa getVariable [QGVAR(connectedRadio), ""];
if (_radioId != "") then {
    [_gsa, _unit, _radioId] call FUNC(disconnectServer);
};

deleteVehicle _gsa;
[QGVAR(receiveItem), [_unit, _item], _unit] call CBA_fnc_targetEvent;
