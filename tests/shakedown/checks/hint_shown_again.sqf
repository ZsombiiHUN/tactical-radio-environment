// @check HINT-01 A hint that is shown again stays for its full time, and still goes away
// @setups sp
// @tags hints

private _shown = ["p1", {
    private _wait = { private _end = diag_tickTime + _this; waitUntil { diag_tickTime > _end } };
    private _up = { tre_sys_list_hintBuffer findIf { _x isNotEqualTo [] && {(_x select 0) == "t_hint"} } != -1 };
    ["t_hint", "A", "", "", 2] call tre_sys_list_fnc_displayHint;
    1.5 call _wait;
    ["t_hint", "B", "", "", 2] call tre_sys_list_fnc_displayHint;
    1 call _wait;
    private _result = [call _up];
    1.5 call _wait;
    _result pushBack (call _up);
    // A hint without an end is not removed by the time of an earlier one
    ["t_hint", "C", "", "", 1] call tre_sys_list_fnc_displayHint;
    ["t_hint", "D", "", ""] call tre_sys_list_fnc_displayHint;
    1.5 call _wait;
    _result pushBack (call _up);
    ["t_hint"] call tre_sys_list_fnc_hideHint;
    _result pushBack (call _up);
    _result
}, [], 15] call skd_fnc_on;
[_shown, "==", [true, false, true, false], "after 1 s of 2, after 2.5 s, without an end, hidden by hand"] call skd_fnc_expect;
