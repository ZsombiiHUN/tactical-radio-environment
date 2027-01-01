#include "script_component.hpp"
/*
 * Author: TRE
 * Adds the panels of both devices to the scroll menu of the player's unit, and keeps a dropped beacon going.
 *
 * Arguments:
 * 0: Unit <OBJECT>
 *
 * Return Value:
 * None
 *
 * Example:
 * [player] call tre_sys_beacon_fnc_equip
 *
 * Public: No
 */

params ["_unit"];
if (isNull _unit || {_unit getVariable [QGVAR(equipped), false]}) exitWith {};
_unit setVariable [QGVAR(equipped), true];
_unit addAction [localize LSTRING(toggleReceiver), {[false] call FUNC(openPanel)}, nil, 1.8, false, true, "",
    "_this == _target && {currentWeapon _this == 'TRE_DirectionFinder'}"];
_unit addAction [localize LSTRING(toggleBeacon), {[true] call FUNC(openPanel)}, nil, 1.7, false, true, "",
    "_this == _target && {'TRE_EmergencyBeacon' in items _this}"];
_unit addAction [localize LSTRING(deploy), {[] call FUNC(deploy)}, nil, 1.65, false, true, "",
    "_this == _target && {isNull objectParent _this} && {tre_sys_beacon_transmitting} && {'TRE_EmergencyBeacon' in items _this}"];
_unit addEventHandler ["Put", {
    params ["_unit", "_container", "_item"];
    if (_item != BEACON_ITEM || {_unit != player}) exitWith {};
    if (isServer) then {
        [_unit, _container] call FUNC(dropBeacon);
    } else {
        [_unit, _container] remoteExecCall [QFUNC(dropBeacon), 2];
    };
}];
