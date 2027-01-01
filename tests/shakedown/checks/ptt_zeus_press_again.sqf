// @check PTT-05 Pressing the Zeus camera key again right after the release keeps speaking
// @setups sp
// @tags talk
// @timeout 60
private _r = ["p1", {
    call skd_lib_talk; call T_listen; private _r = [];
    private _wait = { private _e = diag_tickTime + _this; waitUntil { diag_tickTime > _e } };
    private _note = { _r pushBack ["startZeusSpeaking" call T_sent, "stopZeusSpeaking" call T_sent, !isNil "tre_sys_zeus_speakFromZeusHandle"] };
    tre_sys_zeus_zeusCommunicateViaCamera = true;
    private _logic = createGroup sideLogic createUnit ["ModuleCurator_F", [4000,4000,0], [], 0, "NONE"];
    player assignCurator _logic; 1 call _wait; openCuratorInterface; 2 call _wait;
    _r pushBack (call tre_sys_core_fnc_inZeus); T_log = [];
    isNil { call tre_sys_zeus_fnc_handleZeusSpeakPress }; 0.5 call _wait; call _note;
    isNil { call tre_sys_zeus_fnc_handleZeusSpeakPressUp }; isNil { call tre_sys_zeus_fnc_handleZeusSpeakPress }; 1 call _wait; call _note;
    isNil { call tre_sys_zeus_fnc_handleZeusSpeakPressUp }; 1 call _wait; call _note;
    findDisplay 312 closeDisplay 2; 1 call _wait; call _note;
    _r
}, [], 25] call skd_fnc_on;
["in Zeus, [starts, stops, speaking]", _r] call skd_fnc_evidence;
[_r, "==", [true, [1, 0, true], [1, 0, true], [1, 1, false], [1, 1, false]], "sequence"] call skd_fnc_expect;
