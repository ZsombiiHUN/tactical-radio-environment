// @check PTT-02 Your own transmission on a rack radio does not block your next press
// @setups sp
// @tags talk
// @timeout 60
private _v = ["B_MRAP_01_F", AGLToASL [4030, 4000, 0], 0] call skd_fnc_create;
["p1", { call skd_lib_talk; call T_listen; player moveInDriver (_this select 0); true }, [_v]] call skd_fnc_on;
private _rack = { ((([_this select 0] call tre_api_fnc_getVehicleRacks) apply { [_x] call tre_sys_rack_fnc_getMountedRadio }) select { "_id_" in toLower _x }) param [0, ""] };
["p1", _rack, "!=", "", "mounted radio", 15, [_v]] call skd_fnc_expectOn;
private _radio = ["p1", _rack, [_v]] call skd_fnc_on;
private _r = ["p1", {
    params ["_v", "_radio"]; private _r = [];
    [_v, player, _radio] call tre_sys_rack_fnc_startUsingMountedRadio;
    // the intercom knob that allows transmitting on the rack
    private _wait = { private _e = diag_tickTime + _this; waitUntil { diag_tickTime > _e } };
    1 call _wait;
    _r pushBack ([_radio] call tre_sys_radio_fnc_canUnitTransmit);
    isNil { [-1] call tre_sys_core_fnc_handleMultiPttKeyPress };
    _r pushBack tre_sys_core_pttKeyDown;
    // the voice app reports the start of our own transmission
    isNil { [str tre_sys_core_ts3id, 0, netId player, "1", _radio] call tre_sys_core_fnc_remoteStartSpeaking };
    isNil { [-1] call tre_sys_core_fnc_handleMultiPttKeyPressUp };
    0.6 call _wait;
    _r pushBack tre_sys_core_pttKeyDown;
    // pressed again before the stop has come back
    isNil { [-1] call tre_sys_core_fnc_handleMultiPttKeyPress };
    _r pushBack tre_sys_core_pttKeyDown;
    _r pushBack (_radio in ACRE_BLOCKED_TRANSMITTING_RADIOS);
    isNil { [-1] call tre_sys_core_fnc_handleMultiPttKeyPressUp; [str tre_sys_core_ts3id, netId player] call tre_sys_core_fnc_remoteStopSpeaking; tre_sys_core_pttKeyDown = false };
    _r
}, [_v, _radio], 20] call skd_fnc_on;
["may transmit, keyed, released, keyed again, own radio blocked", _r] call skd_fnc_evidence;
[_r select [0, 3], "==", [true, true, false], "control: first press works"] call skd_fnc_expect;
[_r select 3, "==", true, "second press"] call skd_fnc_expect;
