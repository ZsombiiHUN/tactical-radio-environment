// @check PTT-01 Releasing push-to-talk sends the stop, also after another stop message for the radio arrived
// @setups sp
// @tags talk
// @timeout 60
private _id = ["p1", { call skd_lib_talk; call T_listen; "ACRE_PRC152" call T_give }, [], 20] call skd_fnc_on;
private _r = ["p1", {
    params ["_id"]; private _r = [];
    private _wait = { private _e = diag_tickTime + _this; waitUntil { diag_tickTime > _e } };
    private _note = { _r pushBack [_this, tre_sys_core_pttKeyDown, "startRadioSpeaking" call T_sent, "stopRadioSpeaking" call T_sent] };
    [_id] call tre_sys_radio_fnc_setActiveRadio; T_log = []; 0.3 call _wait;
    isNil { [-1] call tre_sys_core_fnc_handleMultiPttKeyPress }; 0.2 call _wait;
    isNil { player setVariable ["tre_sys_core_currentSpeakingRadio", ACRE_BROADCASTING_RADIOID]; [str tre_sys_core_ts3id, netId player] call tre_sys_core_fnc_remoteStopSpeaking };
    0.2 call _wait; "held, a stop arrived" call _note;
    isNil { [-1] call tre_sys_core_fnc_handleMultiPttKeyPressUp }; 5 call _wait; "5 s after release" call _note;
    isNil { [-1] call tre_sys_core_fnc_handleMultiPttKeyPress }; 0.3 call _wait; "pressed again" call _note;
    isNil { [-1] call tre_sys_core_fnc_handleMultiPttKeyPressUp }; 1 call _wait; "released again" call _note;
    _r
}, [_id], 25] call skd_fnc_on;
["[moment, key counted as down, starts sent, stops sent]", _r] call skd_fnc_evidence;
[(_r select 1) select [1, 3], "==", [false, 1, 1], "after the release"] call skd_fnc_expect;
