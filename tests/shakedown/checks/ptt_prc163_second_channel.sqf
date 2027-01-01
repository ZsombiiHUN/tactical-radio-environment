// @check PTT-03 A PRC-163 transmission on M2 stays on M2 when a listener changes a channel
// @setups sp
// @tags talk
// @timeout 60
private _ids = ["p1", { call skd_lib_talk; private _a = "ACRE_PRC163" call T_give; private _b = "ACRE_PRC163" call T_give; [_a, _b] }, [], 35] call skd_fnc_on;
_ids params ["_tx", "_own"];
private _unit = ["B_Soldier_F", AGLToASL [4005, 4000, 0], 0] call skd_fnc_create;
["p1", { params ["_tx", "_unit"]; isNil { ["77", 0, netId _unit, "1", _tx + "~1"] call tre_sys_core_fnc_remoteStartSpeaking; }; true }, [_tx, _unit]] call skd_fnc_on;
private _read = { [_this select 0, "remoteTxChannel", -99] call tre_sys_data_fnc_getScratchData };
["control: M2 (1) at the start", { ["p1", _read, "==", 1, "transmit receiver", 2, [_tx]] call skd_fnc_expectOn }] call skd_fnc_step;
private _before = ["p1", { ([_this select 0, "getCurrentChannelData"] call tre_sys_data_fnc_dataEvent) getVariable "frequencyTX" }, [_tx]] call skd_fnc_on;
["p1", { [_this select 0, "setCurrentChannel", 5] call tre_sys_data_fnc_dataEvent; private _t = diag_frameNo + 5; waitUntil { diag_frameNo > _t }; true }, [_own]] call skd_fnc_on;
private _after = ["p1", { ([_this select 0, "getCurrentChannelData"] call tre_sys_data_fnc_dataEvent) getVariable "frequencyTX" }, [_tx]] call skd_fnc_on;
["transmit frequency before and after", [_before, _after]] call skd_fnc_evidence;
private _ch = ["p1", _read, [_tx]] call skd_fnc_on;
["p1", { ["77", netId (_this select 0)] call tre_sys_core_fnc_remoteStopSpeaking; true }, [_unit]] call skd_fnc_on;
[_ch, "==", 1, "transmit receiver after the listener changed another radio's channel"] call skd_fnc_expect;
