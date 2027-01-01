// @check MENU-12 COMSEC NONE on the PRC-152 keeps the key number
// @setups sp
// @tags radios menus
// @timeout 50
private _id = ["p1", { call skd_lib_radio; "ACRE_PRC152" call T_give }, [], 20] call skd_fnc_on;
private _r = ["p1", {
    params ["_id"]; private _r = [];
    isNil { [_id] call tre_sys_radio_fnc_openRadio }; sleep 0.3;
    private _key = { [_this, controlNull, 0] call tre_sys_prc152_fnc_onButtonPress };
    private _ch = { private _c = ([_id, "getState", "channels"] call tre_sys_data_fnc_dataEvent) select ([_id, "getCurrentChannel"] call tre_sys_data_fnc_dataEvent); [_c getVariable "encryption", _c getVariable "tek"] };
    isNil {
        _r pushBack (call _ch);
        ["PGM PRESET"] call tre_sys_prc152_fnc_changeMenu; ["COMSEC"] call tre_sys_prc152_fnc_changeMenu;
        "6" call _key; "6" call _key; "6" call _key; "ENT" call _key;
        _r pushBack (call _ch);
    };
    closeDialog 0; _r
}, [_id]] call skd_fnc_on;
["[encryption, key] before, after COMSEC NONE", _r] call skd_fnc_evidence;
[(_r select 1) select 0, "==", 0, "control: encryption off"] call skd_fnc_expect;
[(_r select 1) select 1, "==", (_r select 0) select 1, "key number"] call skd_fnc_expect;
