#include "script_component.hpp"
/*
 * Author: TRE
 * Adds the RJ-1 to the scroll menu of the player's unit.
 *
 * Arguments:
 * 0: Unit <OBJECT>
 *
 * Return Value:
 * None
 *
 * Example:
 * [player] call tre_sys_jamming_fnc_soldierEquip
 *
 * Public: No
 */

params ["_unit"];

if (isNull _unit || {_unit getVariable [QGVAR(soldierEquipped), false]}) exitWith {};
_unit setVariable [QGVAR(soldierEquipped), true];
_unit addAction [localize LSTRING(soldier_open), {[] call FUNC(soldierPanel)}, nil, 1.6, false, true, "",
    "_this == _target && {'TRE_SoldierJammer' in items _this}"];
