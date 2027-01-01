// @check MENU-08 A preset name entered under GENERAL CONFIG on the PRC-152 is saved
// @setups sp
// @tags radios menus
// @timeout 50
private _id = ["p1", { call skd_lib_radio; "ACRE_PRC152" call T_give }, [], 20] call skd_fnc_on;
private _r = ["p1", {
    params ["_id"]; private _r = [];
    isNil { [_id] call tre_sys_radio_fnc_openRadio }; sleep 0.3;
    private _key = { [_this, controlNull, 0] call tre_sys_prc152_fnc_onButtonPress };
    private _ch = { (([_id, "getState", "channels"] call tre_sys_data_fnc_dataEvent) select ([_id, "getCurrentChannel"] call tre_sys_data_fnc_dataEvent)) getVariable "description" };
    isNil {
        _r pushBack (call _ch);
        ["PGM PRESET"] call tre_sys_prc152_fnc_changeMenu; ["GENERAL CONFIG"] call tre_sys_prc152_fnc_changeMenu;
        [_id, "menuString", "TESTNAME"] call tre_sys_data_fnc_setScratchData;
        "ENT" call _key; "ENT" call _key;
        _r pushBack (call _ch);
        _r pushBack ([_id, "getState", "pgm_preset_description"] call tre_sys_data_fnc_dataEvent);
        _r pushBack ([_id, "getState", "currentMenu"] call tre_sys_data_fnc_dataEvent);
    };
    closeDialog 0; _r
}, [_id]] call skd_fnc_on;
["name before, after, entered text still waiting, menu", _r] call skd_fnc_evidence;
[_r select 1, "==", "TESTNAME", "preset name"] call skd_fnc_expect;
