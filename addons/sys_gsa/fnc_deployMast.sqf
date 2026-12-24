#include "script_component.hpp"
/*
 * Author: TRE
 * Sets up the antenna mast packed in the backpack a unit wears.
 *
 * Arguments:
 * 0: Unit, local <OBJECT>
 *
 * Return Value:
 * Started <BOOL>
 *
 * Example:
 * [acre_player] call tre_sys_gsa_fnc_deployMast
 *
 * Public: No
 */

params ["_unit"];

if !([_unit] call FUNC(canDeployMast)) exitWith { false };

private _mastClass = [_unit] call FUNC(getPackedMast);
([_unit, _mastClass] call FUNC(findMastSite)) params ["_position", "_reason"];
if (_position isEqualTo []) exitWith {
    [[ICON_RADIO_CALL], [_reason]] call CBA_fnc_notify;
    false
};

[
    _unit,
    localize LSTRING(deployingMast),
    [_unit, _mastClass, getPosASL _unit, getDir _unit],
    {
        (_this select 0) params ["_unit", "_mastClass", "_start"];
        [_unit] call FUNC(canDeployMast)
        && {([_unit] call FUNC(getPackedMast)) == _mastClass}
        && {getPosASL _unit distance _start < 1}
    },
    {
        (_this select 0) params ["_unit", "_mastClass", "_start", "_facing"];
        // Something may have been parked or built here meanwhile
        ([_unit, _mastClass, _start, _facing] call FUNC(findMastSite)) params ["_position", "_reason", "_direction"];
        if (_position isEqualTo []) exitWith {
            [[ICON_RADIO_CALL], [_reason]] call CBA_fnc_notify;
        };

        removeBackpackGlobal _unit;
        private _mast = createVehicle [_mastClass, [0, 0, 0], [], 0, "CAN_COLLIDE"];
        _mast setDir _direction;
        _mast setVectorUp [0, 0, 1];
        _mast setPosWorld _position; // the origin of the model is at the base plate
        [QGVAR(mastDeployed), [_mast, _unit]] call CBA_fnc_globalEvent;
    }
] call FUNC(mastProgress);

true
