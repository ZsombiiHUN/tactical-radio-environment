#include "script_component.hpp"
/*
 * Author: TRE
 * The object a Zeus module was placed on, and removes the module.
 *
 * Arguments:
 * 0: Module <OBJECT>
 *
 * Return Value:
 * Object, objNull for the ground <OBJECT>
 *
 * Example:
 * [module] call tre_sys_radiosetup_fnc_moduleTarget
 *
 * Public: No
 */

params ["_logic"];

private _mouseOver = missionNamespace getVariable ["bis_fnc_curatorObjectPlaced_mouseOver", [""]];
private _object = [objNull, _mouseOver param [1, objNull]] select ((_mouseOver select 0) isEqualTo "OBJECT");
if (isNull _object) then {
    _object = attachedTo _logic;
};
deleteVehicle _logic;

_object
