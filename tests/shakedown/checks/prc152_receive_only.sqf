// @check MENU-07 A receive-only frequency programmed on the PRC-152 is saved
// @setups sp
// @tags radios menus
// @timeout 50
private _id = ["p1", { call skd_lib_radio; "ACRE_PRC152" call T_give }, [], 20] call skd_fnc_on;
private _r = ["p1", {
    params ["_id"]; private _r = [];
    isNil { [_id] call tre_sys_radio_fnc_openRadio }; sleep 0.3;
    private _key = { [_this, controlNull, 0] call tre_sys_prc152_fnc_onButtonPress };
    private _ch = { private _c = ([_id, "getState", "channels"] call tre_sys_data_fnc_dataEvent) select ([_id, "getCurrentChannel"] call tre_sys_data_fnc_dataEvent); [_c getVariable "frequencyrx", _c getVariable "frequencytx", _c getVariable "rxonly"] };
    isNil {
        _r pushBack (call _ch);
        // control: 77.5 MHz, NO, USE RX
        ["PGM PRESET"] call tre_sys_prc152_fnc_changeMenu; ["FREQUENCY"] call tre_sys_prc152_fnc_changeMenu;
        [_id, "menuFrequency", 77.5] call tre_sys_data_fnc_setScratchData;
        "ENT" call _key; "ENT" call _key; "ENT" call _key;
        _r pushBack (call _ch);
        // 66.5 MHz, receive only
        ["PGM PRESET"] call tre_sys_prc152_fnc_changeMenu; ["FREQUENCY"] call tre_sys_prc152_fnc_changeMenu;
        [_id, "menuFrequency", 66.5] call tre_sys_data_fnc_setScratchData;
        "ENT" call _key; "9" call _key; "ENT" call _key;
        _r pushBack (call _ch);
        _r pushBack ([_id, "getState", "currentMenu"] call tre_sys_data_fnc_dataEvent);
    };
    closeDialog 0; _r
}, [_id]] call skd_fnc_on;
["[RX, TX, receive only]: start, after 77.5 normal, after 66.5 receive only, menu", _r] call skd_fnc_evidence;
[(_r select 1) select 0, "==", 77.5, "control: a normal frequency is saved"] call skd_fnc_expect;
[[(_r select 2) select 0, (_r select 2) select 2], "==", [66.5, true], "receive-only frequency"] call skd_fnc_expect;
