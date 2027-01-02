// @check SPEC-01 People in the spectator list are muted and unmuted at once when the player's own state changes
// @setups sp
// @tags spectator
// @timeout 60

private _result = ["p1", {
    call skd_lib_talk;
    call T_listen;
    if (isNil "tre_sys_core_fullListTime") then { [] call tre_sys_core_fnc_muting }; // normally started with the first ID from the voice app
    // Seconds until the message for a player comes, -1 if it does not
    private _until = {
        params ["_text", "_limit"];
        private _start = diag_tickTime;
        waitUntil { T_log findIf { ("setMuted" in _x) && {_text in _x} } != -1 || {diag_tickTime > _start + _limit} };
        [-1, diag_tickTime - _start] select (T_log findIf { ("setMuted" in _x) && {_text in _x} } != -1)
    };
    private _result = [];
    ACRE_SPECTATORS_LIST = [98];
    ["98,1,", 7] call _until;
    // Each step starts right after a full update, which comes every 5 s
    T_log = []; ["98,1,", 7] call _until;
    T_log = []; ACRE_SPECTATORS_LIST = [98, 99]; _result pushBack (["99,1,", 7] call _until);
    // Comes back to life, then dies again between two full updates
    T_log = []; ["99,1,", 7] call _until;
    ACRE_SPECTATORS_LIST = [98]; private _end = diag_tickTime + 0.6; waitUntil { diag_tickTime > _end };
    T_log = []; ACRE_SPECTATORS_LIST = [98, 99]; _result pushBack (["99,1,", 7] call _until);
    T_log = []; ["98,1,", 7] call _until;
    T_log = []; ACRE_IS_SPECTATOR = true; _result pushBack (["99,0,", 7] call _until);
    _result pushBack ([-1, 100] select (T_log findIf { "99,1," in _x } != -1));
    T_log = []; ["98,0,", 7] call _until;
    T_log = []; ACRE_IS_SPECTATOR = false; _result pushBack (["99,1,", 7] call _until);
    ACRE_SPECTATORS_LIST = [];
    _result
}, [], 55] call skd_fnc_on;
["seconds: dies, dies again, player becomes a spectator, (muted in the same step: 100), player leaves the spectator", _result] call skd_fnc_evidence;
[_result findIf { _x > 1 }, "==", -1, "no step takes longer than a second"] call skd_fnc_expect;
[[0, 1, 2, 4] findIf { (_result select _x) < 0 }, "==", -1, "every message comes"] call skd_fnc_expect;
