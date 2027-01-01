// @check MENU-03 A SEM 70 in a SEM 90 rack transmits with the power of the rack
// @setups sp
// @tags radios menus
// @timeout 40
private _id = ["p1", { call skd_lib_radio; "ACRE_SEM70" call T_give }, [], 20] call skd_fnc_on;
private _r = ["p1", {
    params ["_id"]; private _r = [];
    isNil {
        [_id, "setState", ["powerSource", "VAU"]] call tre_sys_data_fnc_dataEvent;
        private _ch = [_id, "getCurrentChannel"] call tre_sys_data_fnc_dataEvent;
        _r = [([_id, "getChannelData", _ch] call tre_sys_data_fnc_dataEvent) getVariable "power", ([_id, "getCurrentChannelData"] call tre_sys_data_fnc_dataEvent) getVariable "power"];
    };
    _r
}, [_id]] call skd_fnc_on;
["power from getChannelData and getCurrentChannelData", _r] call skd_fnc_evidence;
[_r select 1, "==", _r select 0, "power of the current channel (used for transmitting), expected that of getChannelData"] call skd_fnc_expect;
