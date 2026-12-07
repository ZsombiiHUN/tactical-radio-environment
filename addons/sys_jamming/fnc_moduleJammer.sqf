#include "script_component.hpp"
/*
 * Author: TRE
 * Eden module: a global jammer on every object synchronised to the module, or on the module itself when nothing is.
 *
 * Arguments:
 * 0: Module <OBJECT>
 * 1: Synchronised units (unused, all synchronised objects are used) <ARRAY>
 * 2: Activated <BOOL>
 *
 * Return Value:
 * None
 *
 * Example:
 * [module, [], true] call tre_sys_jamming_fnc_moduleJammer
 *
 * Public: No
 */

params ["_logic", "", ["_activated", true]];

if (!isServer || {!_activated}) exitWith {};

private _power = _logic getVariable ["Power", JAMMER_DEFAULT_POWER];
private _band = [_logic getVariable ["BandMin", 30], _logic getVariable ["BandMax", 88]];
private _height = _logic getVariable ["Height", -1];
private _on = _logic getVariable ["On", true];
private _sides = [-1, [], [west], [east], [independent]] select (((_logic getVariable ["Sides", 0]) max 0) min 4);

private _objects = (synchronizedObjects _logic) select {!(_x isKindOf "Logic")};
if (_objects isEqualTo []) then {
    _objects = [_logic];
};

private _ids = _objects apply {
    private _id = [_x, _power, _band, _sides, true, _height, _on] call FUNC(addJammer);
    _x setVariable [QGVAR(jammerId), _id, true];
    _id
};
_logic setVariable [QGVAR(jammerIds), _ids, true];
INFO_2("Jamming module: %1 jammer(s) %2",count _ids,_ids);
