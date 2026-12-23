#include "script_component.hpp"
/*
 * Author: TRE
 * Handles the answer of the server that all IDs of a radio type are taken. The radio monitor asks again later.
 *
 * Arguments:
 * 0: Unit that asked <OBJECT>
 * 1: Radio base class <STRING>
 *
 * Return Value:
 * None
 *
 * Example:
 * [acre_player, "ACRE_PRC343"] call tre_sys_radio_fnc_onNoRadioId
 *
 * Public: No
 */

params ["_unit", "_class"];

if (_unit != acre_player) exitWith {};

_class = toLower _class;
// Tell the player once, not on every try
if !(_class in GVAR(noRadioIds)) then {
    private _displayName = getText (configFile >> "CfgWeapons" >> _class >> "displayName");
    [[ICON_RADIO_CALL], [format [localize LSTRING(noRadioId), _displayName]], true] call CBA_fnc_notify;
};
GVAR(noRadioIds) set [_class, diag_tickTime];
GVAR(requestingNewId) = false;
