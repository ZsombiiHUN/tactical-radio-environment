#include "script_component.hpp"
/*
 * Author: TRE
 * Whether a unit belongs to the people a radio setup is for.
 *
 * Arguments:
 * 0: ["players", player UIDs], ["group", group], ["side", side] or ["all"] <ARRAY>
 * 1: Unit <OBJECT>
 *
 * Return Value:
 * Belongs to it <BOOL>
 *
 * Example:
 * [["side", west], player] call tre_sys_radiosetup_fnc_matches
 *
 * Public: No
 */

params ["_scope", "_unit"];
_scope params ["_kind", "_value"];

switch (_kind) do {
    case "players": {(getPlayerUID _unit) in _value};
    case "group": {(group _unit) isEqualTo _value};
    case "side": {(side group _unit) isEqualTo _value};
    case "all": {true};
    default {false};
}
