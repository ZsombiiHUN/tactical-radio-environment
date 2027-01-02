#include "script_component.hpp"
/*
 * Author: TRE
 * Turns a setup into assignments for the server: one for everybody chosen, or one for each group when a radio counts up
 * from group to group. Groups count in the order of their names.
 *
 * Arguments:
 * 0: Rows, each with "every group its own channel" as the last value <ARRAY>
 * 1: Who it is for (fnc_matches) <ARRAY>
 * 2: The chosen players <ARRAY>
 *
 * Return Value:
 * Assignments, each [scope, rows] <ARRAY>
 *
 * Example:
 * [_rows, ["all"], allPlayers] call tre_sys_radiosetup_fnc_buildAssignments
 *
 * Public: No
 */

params ["_rows", "_scope", "_units"];

if (_rows findIf {_x select 5} == -1) exitWith {[[_scope, _rows apply {_x select [0, 5]}]]};

private _groups = [];
{_groups pushBackUnique group _x} forEach _units;
_groups = [_groups, [], {format ["%1 %2", side _x, groupId _x]}] call BIS_fnc_sortBy;

_groups apply {
    private _group = _x;
    private _steps = _groups find _group;
    private _groupScope = if ((_scope select 0) == "players") then {
        ["players", (_units select {group _x == _group}) apply {getPlayerUID _x}]
    } else {
        ["group", _group]
    };
    [_groupScope, _rows apply {
        private _row = _x select [0, 5];
        if (_x select 5) then {_row set [1, [_row select 0, _row select 1, _steps] call FUNC(nextChannel)]};
        _row
    }]
}
