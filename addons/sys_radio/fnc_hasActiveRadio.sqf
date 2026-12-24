#include "script_component.hpp"
/*
 * Author: TRE
 * Returns whether the player still has the active radio and can use it: in the inventory, borrowed, in a rack or put away by the arsenal.
 *
 * Arguments:
 * 0: Radio IDs in the inventory <ARRAY>
 *
 * Return Value:
 * Player has the active radio <BOOL>
 *
 * Example:
 * [_radios] call tre_sys_radio_fnc_hasActiveRadio
 *
 * Public: No
 */

params ["_inventory"];

if (ACRE_ACTIVE_RADIO == "") exitWith {false};

private _radios = _inventory - ACRE_EXTERNALLY_USED_PERSONAL_RADIOS;
_radios append ACRE_ACTIVE_EXTERNAL_RADIOS;
_radios append ACRE_ACCESSIBLE_RACK_RADIOS;
_radios append ACRE_HEARABLE_RACK_RADIOS;
_radios append ACRE_ARSENAL_RADIOS;

(_radios findIf {_x == ACRE_ACTIVE_RADIO}) != -1
