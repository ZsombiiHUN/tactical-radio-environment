// @check MENU-15 A PRC-152 and PRC-117F hear again after stepping to a receive-only channel while talking
// @setups sp
// @tags radios menus
// @timeout 60
private _ids = ["p1", { call skd_lib_radio; ["ACRE_PRC152" call T_give, "ACRE_PRC117F" call T_give] }, [], 35] call skd_fnc_on;
private _r = ["p1", {
    _this apply {
        private _id = _x; private _r = [];
        isNil {
            private _down = { [_id, "PTTDown", false] call tre_sys_data_fnc_getScratchData };
            [_id, "setCurrentChannel", 0] call tre_sys_data_fnc_dataEvent;
            [_id, "handlePTTDown", []] call tre_sys_data_fnc_transEvent; _r pushBack (call _down);
            [_id, "handlePTTUp", []] call tre_sys_data_fnc_transEvent; _r pushBack (call _down);
            (([_id, "getState", "channels"] call tre_sys_data_fnc_dataEvent) select 1) setVariable ["rxonly", true];
            [_id, "cachedFullChannels", []] call tre_sys_data_fnc_setScratchData;
            [_id, "handlePTTDown", []] call tre_sys_data_fnc_transEvent;
            [_id, "setCurrentChannel", 1] call tre_sys_data_fnc_dataEvent;
            [_id, "handlePTTUp", []] call tre_sys_data_fnc_transEvent; _r pushBack (call _down);
        };
        _r
    }
}, _ids] call skd_fnc_on;
["[keyed, released, released on a receive-only channel] of the PRC-152 and PRC-117F", _r] call skd_fnc_evidence;
[_r, "==", [[true, false, false], [true, false, false]], "transmitting flag"] call skd_fnc_expect;
