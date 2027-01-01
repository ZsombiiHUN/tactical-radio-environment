// @check MENU-01 A zeroized PRC-163 no longer decrypts secure traffic
// @setups sp
// @tags radios menus
// @timeout 60
private _ids = ["p1", { call skd_lib_radio; ["ACRE_PRC163" call T_give, "ACRE_PRC163" call T_give] }, [], 35] call skd_fnc_on;
private _r = ["p1", {
    params ["_id", "_sender"]; private _r = [];
    isNil {
        {
            private _ch = [_x, "getCurrentChannel"] call tre_sys_data_fnc_dataEvent;
            (([_x, "getState", "channels"] call tre_sys_data_fnc_dataEvent) select _ch) setVariable ["encryption", 1];
        } forEach _this;
        // A strong signal from the other radio, looked at afresh each time
        private _heard = {
            { [_x, "rxChannelCache", []] call tre_sys_data_fnc_setScratchData } forEach [_id + "#rx0", _id + "#rx1"];
            count ([_id, "handleMultipleTransmissions", [[player, _sender, [1, -50], []]]] call tre_sys_data_fnc_transEvent)
        };
        _r pushBack (call _heard);
        [_id, "setStateCritical", ["zeroized", true]] call tre_sys_data_fnc_dataEvent;
        _r pushBack (call _heard);
    };
    _r
}, _ids] call skd_fnc_on;
["transmissions heard before and after zeroizing", _r] call skd_fnc_evidence;
[_r, "==", [1, 0], "secure transmissions heard before and after zeroizing"] call skd_fnc_expect;
