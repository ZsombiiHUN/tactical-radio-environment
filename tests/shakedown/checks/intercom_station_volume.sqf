// @check CREW-06 The volume of the intercom station scales what is heard from a rack radio
// @setups sp
// @tags crew
// @timeout 90

private _v = ["B_APC_Wheeled_01_cannon_F", AGLToASL [4100, 4000, 0], 0] call skd_fnc_create;
private _o = ["B_Soldier_F", AGLToASL [4110, 4020, 0], 0] call skd_fnc_create;
private _r = ["p1", {
    params ["_v", "_o"];
    call skd_lib_crew; call C_listen; call C_core;
    private _tx = "ACRE_PRC152" call C_give;
    player removeItem _tx; _o addBackpack "B_Carryall_khk"; _o addItem _tx;
    isNil { player moveInCommander _v };
    private _end = diag_tickTime + 15;
    waitUntil { (_v call C_mounted) isNotEqualTo [] || {diag_tickTime > _end} };
    2 call C_wait;
    private _radio = ((_v call C_mounted) select 0) select 1;
    tre_sys_intercom_activeIntercom = 0;
    isNil { [controlNull, 0] call tre_sys_intercom_fnc_vic3ffcsOnMonitorKnobPress };
    1 call C_wait;
    isNil { ["77", 0, netId _o, "1", _tx] call tre_sys_core_fnc_remoteStartSpeaking };
    2 call C_wait;
    // updateSpeakingData: r, ID, muted language, number of radios, volume, ...
    private _heard = {
        C_log = []; 1.5 call C_wait;
        private _sent = C_log select { (_x find "updateSpeakingData:r,77") == 0 };
        parseNumber ((((_sent param [count _sent - 1, ""]) splitString ",") param [4, "-1"]))
    };
    private _volumes = [1, 0.5, 0, 1] apply {
        isNil { [_v, player, 0, "volume", _x] call tre_sys_intercom_fnc_setStationConfiguration };
        call _heard
    };
    // Accent: 20 % less while the crew talks. Nobody else is there, so the player is the one on the intercom
    isNil { [_v, 0, true] call tre_sys_intercom_fnc_handleAccent; tre_sys_core_speakers pushBack player };
    _volumes pushBack (call _heard);
    isNil { tre_sys_core_speakers = tre_sys_core_speakers - [player]; ["77", netId _o] call tre_sys_core_fnc_remoteStopSpeaking };
    [[_radio, "getVolume"] call tre_sys_data_fnc_dataEvent, _volumes]
}, [_v, _o], 60] call skd_fnc_on;
["the radio's own volume; sent at station volume 1, 0.5, 0, 1, and 1 with accent", _r] call skd_fnc_evidence;
_r params ["_own", "_volumes"];
[_own, ">", 0, "control: the radio's own volume"] call skd_fnc_expect;
{
    _x params ["_index", "_factor", "_text"];
    [abs ((_volumes select _index) - _own * _factor), "<", 0.01, format ["difference to the expected volume: %1", _text]] call skd_fnc_expect;
} forEach [[0, 1, "full station volume"], [1, 0.5, "half"], [2, 0, "off"], [3, 1, "full again"], [4, 0.8, "accent while the crew talks"]];
