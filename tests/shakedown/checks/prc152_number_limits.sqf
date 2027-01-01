// @check MENU-13 The PRC-152 refuses a preset number outside the limits
// @setups sp
// @tags radios menus
// @timeout 50
private _id = ["p1", { call skd_lib_radio; "ACRE_PRC152" call T_give }, [], 20] call skd_fnc_on;
private _r = ["p1", {
    params ["_id"]; private _r = [];
    isNil { [_id] call tre_sys_radio_fnc_openRadio }; sleep 0.3;
    private _key = { [_this, controlNull, 0] call tre_sys_prc152_fnc_onButtonPress };
    isNil {
        ["SYSTEM PRESET CONFIG"] call tre_sys_prc152_fnc_changeMenu;
        // The menu on the screen, by its title
        private _title = { private _m = [_id, "getState", "currentMenu"] call tre_sys_data_fnc_dataEvent; if (_m isEqualType []) then { _m select 1 } else { _m } };
        private _start = call _title;
        "0" call _key; "0" call _key; "ENT" call _key;
        _r = [call _title];
        "0" call _key; "7" call _key; "ENT" call _key;
        _r append [[_id, "getState", "pgm_preset_number"] call tre_sys_data_fnc_dataEvent, call _title, _start];
    };
    closeDialog 0; _r
}, [_id]] call skd_fnc_on;
["menu after 00, stored number and menu after 07", _r] call skd_fnc_evidence;
[_r select 0, "==", _r select 3, "menu before entering 00 and after"] call skd_fnc_expect;
[_r select 2, "!=", _r select 3, "menu after 07"] call skd_fnc_expect;
[_r select 1, "==", 7, "preset number stored after entering 07"] call skd_fnc_expect;
