#include "script_component.hpp"
/*
 * Author: TRE
 * Zeus module Radio Setup: opens the setup window for the unit, vehicle crew or group it is placed on. On the ground
 * the setup starts with every player.
 *
 * Arguments:
 * 0: Module <OBJECT>
 *
 * Return Value:
 * None
 *
 * Example:
 * [module] call tre_sys_radiosetup_fnc_moduleRadioSetup
 *
 * Public: No
 */

params ["_logic"];

if (!local _logic) exitWith {};
private _object = [_logic] call FUNC(moduleTarget);
// The Zeus display still handles the click that placed the module
[LINKFUNC(openSetup), [_object]] call CBA_fnc_execNextFrame;
