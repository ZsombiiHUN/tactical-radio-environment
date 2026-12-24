#include "script_component.hpp"
/*
 * Author: TRE
 * Puts a packed antenna mast on a unit's back, or on the ground if there is no room for it any more.
 *
 * Arguments:
 * 0: Unit, local <OBJECT>
 * 1: Backpack class name <STRING>
 * 2: Position ASL of the mast <ARRAY>
 *
 * Return Value:
 * None
 *
 * Example:
 * [acre_player, "TRE_OE254_Bag", getPosASL acre_player] call tre_sys_gsa_fnc_receiveMast
 *
 * Public: No
 */

params ["_unit", "_backpack", "_position"];

if (alive _unit && {backpack _unit == ""}) exitWith {
    _unit addBackpackGlobal _backpack;
};

private _holder = createVehicle ["GroundWeaponHolder", [0, 0, 0], [], 0, "CAN_COLLIDE"];
_holder setPosASL _position;
_holder addBackpackCargoGlobal [_backpack, 1];
