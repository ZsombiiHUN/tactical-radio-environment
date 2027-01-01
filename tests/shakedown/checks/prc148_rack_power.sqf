// @check MENU-05 The power of a PRC-148 follows the rack it is put in
// @setups sp
// @tags radios menus
// @timeout 40
private _id = ["p1", { call skd_lib_radio; "ACRE_PRC148" call T_give }, [], 20] call skd_fnc_on;
private _r = ["p1", {
    params ["_id"]; private _r = [];
    isNil {
        private _power = { ([_id, "getCurrentChannelData"] call tre_sys_data_fnc_dataEvent) getVariable "power" };
        private _ch = [_id, "getCurrentChannel"] call tre_sys_data_fnc_dataEvent;
        private _fresh = { ([_id, "getChannelData", _ch] call tre_sys_data_fnc_dataEvent) getVariable "power" };
        _r = [call _power];
        [_id, "setState", ["powerSource", "VAU"]] call tre_sys_data_fnc_dataEvent;
        _r append [call _power, call _fresh];
        [_id, "cachedFullChannels", []] call tre_sys_data_fnc_setScratchData;
        _r pushBack (call _power);
    };
    _r
}, [_id]] call skd_fnc_on;
["power: on battery, on vehicle power, getChannelData, with the cache emptied", _r] call skd_fnc_evidence;
[_r select 3, "!=", _r select 0, "control: vehicle power gives another value"] call skd_fnc_expect;
[_r select 1, "==", _r select 3, "power after mounting"] call skd_fnc_expect;
