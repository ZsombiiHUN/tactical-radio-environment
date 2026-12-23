#include "script_component.hpp"
/*
 * Author: TRE
 * Returns the player who does the work on a vehicle rack for a function that runs on the server. Players whose game is
 * still loading are left out: they would miss the event.
 *
 * Arguments:
 * 0: Condition the unit should meet <CODE> (default: {})
 *
 * Return Value:
 * First connected player that meets the condition, or the first one if none does; objNull if no player is ready <OBJECT>
 *
 * Example:
 * _player = [] call tre_api_fnc_getRackPlayer;
 *
 * Public: No
 */

params [
    ["_condition", {}, [{}]]
];

if (_condition isEqualTo {} && {!isDedicated}) exitWith {acre_player};

private _players = ([] call CBA_fnc_players) select {local _x || {(owner _x) in EGVAR(sys_data,syncedClients)}};
if (_condition isEqualTo {}) exitWith {_players param [0, objNull]};

private _index = _players findIf {[_x] call _condition};
if (_index == -1 && {_players isNotEqualTo []}) then {
    WARNING_1("No unit found for condition %1 - defaulting to first player",_condition);
    _index = 0;
};

if (_index == -1) exitWith {objNull};

_players select _index
