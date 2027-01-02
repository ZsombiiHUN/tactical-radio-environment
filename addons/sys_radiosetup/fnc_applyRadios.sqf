#include "script_component.hpp"
/*
 * Author: TRE
 * Player: gives and removes radios for a setup, then tunes them once each has its ID (fnc_tuneRadios).
 *
 * Arguments:
 * 0: Rows <ARRAY>
 * 1: Mode <NUMBER>
 * 2: Talk keys in the order of the rows <BOOL>
 * 3: Tell the player <BOOL>
 * 4: Client that wants to know about problems, -1 for nobody <NUMBER>
 *
 * Return Value:
 * None
 *
 * Example:
 * [_rows, 0, true, true, -1] call tre_sys_radiosetup_fnc_applyRadios
 *
 * Public: No
 */

params ["_rows", "_mode", "_keys", "_notify", "_zeus"];

private _isLeader = (leader group player) isEqualTo player;
_rows = _rows select {(_x select 2) == WHO_ALL || {((_x select 2) == WHO_LEADERS) isEqualTo _isLeader}};
if (_rows isEqualTo []) exitWith {};

private _carried = CARRIED_RADIOS(player);
if (_mode == MODE_REPLACE) then {
    {[player, _x] call EFUNC(sys_core,removeGear)} forEach _carried;
    _carried = [];
};

// A radio already carried for each row, or a new one
private _classes = _carried apply {BASE_RADIO(_x)};
private _noRoom = [];
private _ready = _rows select {
    private _class = _x select 0;
    private _index = _classes find _class;
    switch (true) do {
        case (_index != -1): {_classes deleteAt _index; true};
        case (_mode == MODE_TUNE): {false};
        case (player canAdd _class): {player addItem _class; true};
        default {_noRoom pushBack _class; false};
    }
};

if (_noRoom isNotEqualTo []) then {
    if (_zeus >= 0) then {
        ["noRoom", [player, _noRoom]] remoteExecCall [QFUNC(showResult), _zeus];
    };
    systemChat format [LLSTRING(noRoom), (_noRoom apply {getText (configFile >> "CfgWeapons" >> _x >> "displayName")}) joinString ", "];
};
if (_ready isEqualTo []) exitWith {};

private _needed = _ready apply {_x select 0};
[{
    params ["_needed"];
    private _classes = CARRIED_RADIOS(player) apply {BASE_RADIO(_x)};
    [player] call EFUNC(api,isInitialized) && {(_needed findIf {
        private _class = _x;
        ({_x == _class} count _classes) < ({_x == _class} count _needed)
    }) == -1}
}, {
    params ["", "_arguments"];
    _arguments call FUNC(tuneRadios);
}, [_needed, [_ready, _keys, _notify]], 30, {
    // The server had no ID for one of them: tune the others
    params ["", "_arguments"];
    _arguments call FUNC(tuneRadios);
}] call CBA_fnc_waitUntilAndExecute;
nil
