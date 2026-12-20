#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Retrieves the game object of a player from a TeamSpeak ID.
 *
 * Arguments:
 * 0: TeamSpeak ID <STRING|NUMBER>
 *
 * Return Value:
 * Player or objNull if the ID has no current unit <OBJECT>
 *
 * Example:
 * ["1"] call tre_sys_core_fnc_ts3idToPlayer
 *
 * Public: No
 */

params ["_id"];

if (IS_STRING(_id)) then {
    _id = parseNumber _id;
};

private _return = objNull;

{
    if ((_x select 0) == _id) exitWith { _return = _x select 1; };
} forEach (GVAR(playerList));

_return;
