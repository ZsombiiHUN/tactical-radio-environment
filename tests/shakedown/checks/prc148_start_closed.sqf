// @check MENU-06 A PRC-148 finishes starting when its window is closed
// @setups sp
// @tags radios menus
// @timeout 60
private _id = ["p1", { call skd_lib_radio; "ACRE_PRC148" call T_give }, [], 20] call skd_fnc_on;
private _boot = {
    params ["_id", "_close"];
    isNil { [_id] call tre_sys_radio_fnc_openRadio }; sleep 0.5;
    isNil { [_id, "setVolume", 0] call tre_sys_data_fnc_dataEvent; [_id, "setOnOffState", 0] call tre_sys_data_fnc_dataEvent; };
    sleep 0.3;
    isNil { [controlNull, 0, 0, 0, 0, false] call tre_sys_prc148_fnc_onVolumeKnobPress };
    sleep 1;
    if (_close) then { closeDialog 0 };
    private _e = diag_tickTime + 9;
    waitUntil { ([_id, "getOnOffState"] call tre_sys_data_fnc_dataEvent) == 1 || {diag_tickTime > _e} };
    private _r = [_id, "getOnOffState"] call tre_sys_data_fnc_dataEvent;
    closeDialog 0; sleep 0.3;
    _r
};
private _open = ["p1", _boot, [_id, false], 20] call skd_fnc_on;
[_open, "==", 1, "control: on/off state with the window open"] call skd_fnc_expect;
private _closed = ["p1", _boot, [_id, true], 20] call skd_fnc_on;
[_closed, "==", 1, "on/off state after closing the window while it starts"] call skd_fnc_expect;
