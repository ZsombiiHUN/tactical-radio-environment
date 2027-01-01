#include "script_component.hpp"
/*
 * Author: TRE
 * Gives a unit a part of the ground spike antenna, on the ground if there is no room for it any more. A spike and a
 * mast in the inventory become a complete antenna.
 *
 * Arguments:
 * 0: Unit, local <OBJECT>
 * 1: Item class name <STRING>
 *
 * Return Value:
 * None
 *
 * Example:
 * [acre_player, "ACRE_VHF30108SPIKE"] call tre_sys_gsa_fnc_receiveItem
 *
 * Public: No
 */

params ["_unit", "_item"];

if (_item == "ACRE_VHF30108SPIKE" && {"ACRE_VHF30108MAST" in (items _unit)}) then {
    _unit removeItem "ACRE_VHF30108MAST";
    _item = "ACRE_VHF30108";
};

[_unit, _item, true] call CBA_fnc_addItem;
