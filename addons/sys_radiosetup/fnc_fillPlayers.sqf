#include "script_component.hpp"
/*
 * Author: TRE
 * Setup window: lists the players with the radios they carry and marks those the choice above stands for. Called again
 * when the Zeus marks players by hand.
 *
 * Arguments:
 * 0: Mark the players of the choice above <BOOL> (default: true)
 *
 * Return Value:
 * None
 *
 * Example:
 * [] call tre_sys_radiosetup_fnc_fillPlayers
 *
 * Public: No
 */

params [["_mark", true]];

private _display = SETUP_DISPLAY;
if (isNull _display || {_display getVariable [QGVAR(filling), false]}) exitWith {};
private _list = _display displayCtrl IDC_PLAYERS;

if (_mark) then {
    _display setVariable [QGVAR(filling), true];
    private _scope = (_display getVariable QGVAR(scopes)) select ((lbCurSel (_display displayCtrl IDC_WHO)) max 0);
    private _units = [[] call FUNC(players), [], {format ["%1 %2 %3", side group _x, groupId group _x, name _x]}] call BIS_fnc_sortBy;
    _display setVariable [QGVAR(units), _units];
    lbClear _list;
    {
        private _radios = (_x getVariable [QEGVAR(sys_data,radioIdList), []]) apply {[_x, true] call FUNC(radioText)};
        private _index = _list lbAdd format ["%1  (%2)", name _x, groupId group _x];
        _list lbSetTooltip [_index, ([[LLSTRING(setup_noRadios)], _radios] select (_radios isNotEqualTo [])) joinString endl];
        _list lbSetTextRight [_index, (_radios apply {(_x splitString ":") select 0}) joinString ", "];
        _list lbSetColor [_index, [side group _x, false] call BIS_fnc_sideColor];
        _list lbSetSelected [_index, [_scope, _x] call FUNC(matches)];
    } forEach _units;
    _display setVariable [QGVAR(filling), false];
};

private _units = _display getVariable [QGVAR(units), []];
private _chosen = (lbSelection _list) apply {_units select _x};
_display setVariable [QGVAR(chosen), _chosen];
(_display displayCtrl IDC_COUNT) ctrlSetText format [LLSTRING(setup_count), count _chosen];
(_display displayCtrl IDC_APPLY) ctrlEnable (_chosen isNotEqualTo []);
(_display displayCtrl IDC_COPY) ctrlEnable (_chosen isNotEqualTo []);

// Names and frequencies come from the presets of the side, asked once (the answer fills the rows again)
if (_chosen isNotEqualTo []) then {
    private _unit = _chosen select 0;
    private _side = str side group _unit;
    if !(_side in GVAR(sidePresets)) then {
        GVAR(sidePresets) set [_side, createHashMap];
        ["presets", [_unit]] call FUNC(sendRequest);
    };
};
for "_row" from 0 to MAX_ROWS - 1 do {[_row] call FUNC(fillRow)};
nil
