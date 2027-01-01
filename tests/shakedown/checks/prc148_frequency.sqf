// @check MENU-11 Frequency entry on the PRC-148: 6.25 kHz steps, limits, refused values change nothing
// @setups sp
// @tags radios menus
// @timeout 50
private _id = ["p1", { call skd_lib_radio; "ACRE_PRC148" call T_give }, [], 20] call skd_fnc_on;
private _r = ["p1", {
    params ["_id"]; private _r = [];
    isNil { [_id] call tre_sys_radio_fnc_openRadio }; sleep 0.3;
    isNil {
        private _c = ([_id, "getState", "channels"] call tre_sys_data_fnc_dataEvent) select ([_id, "getCurrentChannel"] call tre_sys_data_fnc_dataEvent);
        private _set = { params ["_mod", "_rx", "_tx"]; _c setVariable ["modulation", _mod]; _c setVariable ["frequencyrx", _rx]; _c setVariable ["frequencytx", _tx] };
        private _get = { [_c getVariable "frequencyrx", _c getVariable "frequencytx"] };
        ["NB", 50, 50] call _set; ["05000625", ["frequencyRX", "05000000"]] call tre_sys_prc148_fnc_updateChannelData; _r pushBack (call _get);
        ["NB", 200, 200] call _set; ["20000625", ["frequencyRX", "20000000"]] call tre_sys_prc148_fnc_updateChannelData; _r pushBack (call _get);
        ["FM", 50, 50] call _set; ["60000000", ["frequencyTX", "05000000"]] call tre_sys_prc148_fnc_updateChannelData; _r pushBack (call _get);
        ["FM", 50, 60] call _set; ["60000000", ["frequencyRX", "05000000"]] call tre_sys_prc148_fnc_updateChannelData; _r pushBack (call _get);
    };
    closeDialog 0; _r
}, [_id]] call skd_fnc_on;
["[RX, TX] after entering RX 50.00625, RX 200.00625, TX 600, RX 600 (refused; TX was 60)", _r] call skd_fnc_evidence;
[(_r select 0) select 0, "~=", [50.00625, 0.001], "control"] call skd_fnc_expect;
[[abs (((_r select 1) select 0) - 200.00625) < 0.001, (_r select 2) select 1, (_r select 3) select 1], "==", [true, 50, 60], "200.00625 accepted, TX 600 refused, TX kept when RX is refused"] call skd_fnc_expect;
