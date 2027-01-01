// @check PTT-04 Releasing the Zeus camera key outside Zeus sends no stop to the voice app
// @setups sp
// @tags talk
// @timeout 40
["p1", { call skd_lib_talk; call T_listen; T_log = []; true }] call skd_fnc_on;
["p1", { call tre_sys_zeus_fnc_handleZeusSpeakPress; call tre_sys_zeus_fnc_handleZeusSpeakPressUp; private _t = diag_tickTime + 1.5; waitUntil { diag_tickTime > _t }; true }] call skd_fnc_on;
private _log = ["p1", { T_log select { "ZeusSpeaking" in _x } }] call skd_fnc_on;
[_log, "==", [], "Zeus messages sent for a player who is not in Zeus"] call skd_fnc_expect;
