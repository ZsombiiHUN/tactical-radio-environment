#include "script_component.hpp"
/*
 * Author: TRE
 * Checks the assignments of a radio setup that came over the network.
 *
 * Arguments:
 * 0: Assignments, each [scope (fnc_matches), rows] <ARRAY>
 * 1: [mode, keep, talk keys in order, tell the players] <ARRAY>
 *
 * Return Value:
 * Every value is allowed <BOOL>
 *
 * Example:
 * [[[["all"], [["ACRE_PRC152", 3, 0, -2, "HIGHER"]]]], [0, false, true, true]] call tre_sys_radiosetup_fnc_validSetup
 *
 * Public: No
 */

params [["_assignments", [], [[]]], ["_options", [], [[]]]];

if (!(_options isEqualTypeArray [0, true, true, true]) || {!((_options select 0) in [MODE_GIVE, MODE_TUNE, MODE_REPLACE])}) exitWith {false};
if (_assignments isEqualTo [] || {count _assignments > 300}) exitWith {false};

private _fnc_number = {_this isEqualType 0 && {finite _this} && {_this >= NO_CHANGE} && {_this <= 9999}};
private _fnc_scope = {
    if !(_this isEqualType [] && {_this isNotEqualTo []}) exitWith {false};
    params ["_kind", "_value"];
    if (_kind isEqualTo "all") exitWith {true};
    if (isNil "_value") exitWith {false};
    switch (_kind) do {
        case "players": {_value isEqualType [] && {_value isNotEqualTo []} && {_value isEqualTypeAll ""}};
        case "group": {_value isEqualType grpNull && {!isNull _value}};
        case "side": {_value isEqualType west};
        default {false};
    }
};
private _fnc_row = {
    if !(_this isEqualType [] && {count _this == 5}) exitWith {false};
    params ["_class", "_channel", "_who", "_ear", "_name"];
    _class isEqualType "" && {_class call EFUNC(sys_radio,isBaseClassRadio)}
    && {if (_channel isEqualType []) then {count _channel == 2 && {(_channel findIf {!(_x call _fnc_number)}) == -1}} else {_channel call _fnc_number}}
    && {_who in [WHO_ALL, WHO_LEADERS, WHO_MEMBERS]}
    && {_ear in [EAR_KEEP, EAR_LEFT, EAR_BOTH, EAR_RIGHT, EAR_SPLIT]}
    && {_name isEqualType ""} && {count _name <= NAME_LENGTH}
};

_assignments findIf {
    if !(_x isEqualType [] && {count _x == 2}) then {true} else {
        _x params ["_scope", "_rows"];
        !(_scope call _fnc_scope) || {!(_rows isEqualType [])} || {_rows isEqualTo []} || {count _rows > MAX_ROWS}
        || {(_rows findIf {!(_x call _fnc_row)}) != -1}
    }
} == -1
