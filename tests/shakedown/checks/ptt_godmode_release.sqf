// @check PTT-06 A God Mode key released without having spoken sends no stop
// @setups sp
// @tags talk
// @timeout 40
["p1", { call skd_lib_talk; call T_listen; [0] call tre_sys_godmode_fnc_handlePttKeyPressUp; private _t = diag_tickTime + 1; waitUntil { diag_tickTime > _t }; true }] call skd_fnc_on;
[["p1", { [0] call tre_sys_godmode_fnc_accessAllowed }] call skd_fnc_on, "==", true, "control: has God Mode access"] call skd_fnc_expect;
[["p1", { "stopGodModeSpeaking" call T_sent }] call skd_fnc_on, "==", 0, "stops sent"] call skd_fnc_expect;
