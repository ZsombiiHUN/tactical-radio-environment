#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Sets the given radio as mounted. Must be executed on the server.
 *
 * Arguments:
 * 0: Rack ID <STRING> (default: "")
 * 1: Base radio to mount <STRING> (default: "")
 *
 * Return Value:
 * Setup successful <BOOL>
 *
 * Example:
 * ["ACRE_VRC103_ID_1", "ACRE_PRC117F"] call tre_api_fnc_mountRackRadio
 *
 * Public: Yes
 */

params [
    ["_rackId", "", [""]],
    ["_baseRadio", "", [""]]
];

if (!isServer) exitWith {
    WARNING("Function must be called on the server.");
    false
};

// A player must do the action of mounting a rack
private _player = [] call FUNC(getRackPlayer);
if (isNull _player) exitWith {
    WARNING("No player is connected. Radio is not being mounted.");
    false
};

[QEGVAR(sys_rack,mountRackRadio), [_rackId, _baseRadio], _player] call CBA_fnc_targetEvent;

true
