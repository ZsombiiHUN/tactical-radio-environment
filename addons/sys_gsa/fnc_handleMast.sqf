#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Mounts a mast from the inventory on a ground spike antenna, or takes it off.
 *
 * Arguments:
 * 0: Unit <OBJECT>
 * 1: Ground Spike Antenna <OBJECT>
 * 2: Mount (true) or remove (false) the mast <BOOL>
 *
 * Return Value:
 * None
 *
 * Example:
 * [acre_player, cursorTarget, true] call tre_sys_gsa_fnc_handleMast
 *
 * Public: No
 */

params ["_unit", "_gsa", "_mountMast"];

if (_mountMast) then {
    private _items = items _unit; // hasItem can be a moment old
    if ("ACRE_VHF30108MAST" in _items) exitWith {
        _unit removeItem "ACRE_VHF30108MAST";
    };
    // The mast of a complete antenna, its spike stays
    if ("ACRE_VHF30108" in _items) exitWith {
        _unit removeItem "ACRE_VHF30108";
        [_unit, "ACRE_VHF30108SPIKE", true] call CBA_fnc_addItem;
    };
    _gsa = objNull; // The mast is gone since the action was shown
};
if (isNull _gsa) exitWith {};

// The server decides, so two players working on the same antenna do not get or use two masts
[QGVAR(changeMast), [_unit, _gsa, _mountMast]] call CBA_fnc_serverEvent;
