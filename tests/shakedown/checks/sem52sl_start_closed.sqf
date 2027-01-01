// @check MENU-16 A SEM 52 SL that was switched on stays on when its window is closed at once
// @setups sp
// @tags radios menus
// @timeout 50
private _id = ["p1", { call skd_lib_radio; "ACRE_SEM52SL" call T_give }, [], 20] call skd_fnc_on;
private _on = {
    params ["_id", "_close"];
    [_id, "setState", ["channelKnobPosition", 0]] call tre_sys_data_fnc_dataEvent; [_id, "setOnOffState", 0] call tre_sys_data_fnc_dataEvent;
    isNil { [_id] call tre_sys_radio_fnc_openRadio }; sleep 0.3;
    isNil { [controlNull, 0] call tre_sys_sem52sl_fnc_onChannelKnobPress };
    sleep 0.3; if (_close) then { closeDialog 0 }; sleep 2.5;
    private _r = [_id, "getOnOffState"] call tre_sys_data_fnc_dataEvent; closeDialog 0; sleep 0.3; _r
};
[["p1", _on, [_id, false]] call skd_fnc_on, "==", 1, "control: window left open"] call skd_fnc_expect;
[["p1", _on, [_id, true]] call skd_fnc_on, "==", 1, "on/off state after closing the window"] call skd_fnc_expect;
