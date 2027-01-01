// @check MENU-09 ACTIVE IN LIST and the PA mode of the PRC-117F are saved, PRE skips inactive presets
// @setups sp
// @tags radios menus
// @timeout 50
private _id = ["p1", { call skd_lib_radio; "ACRE_PRC117F" call T_give }, [], 20] call skd_fnc_on;
private _r = ["p1", {
    params ["_id"]; private _r = [];
    isNil { [_id] call tre_sys_radio_fnc_openRadio }; sleep 0.3;
    private _key = { [_this, controlNull, 0] call tre_sys_prc117f_fnc_onButtonPress };
    private _n = [_id, "getCurrentChannel"] call tre_sys_data_fnc_dataEvent;
    private _active = { (([_id, "getState", "channels"] call tre_sys_data_fnc_dataEvent) select ([_id, "getCurrentChannel"] call tre_sys_data_fnc_dataEvent)) getVariable "active" };
    isNil {
        _r pushBack (call _active);
        ["PGM_SELECT_NET"] call tre_sys_prc117f_fnc_changeMenu;
        "ENT" call _key; "9" call _key; "ENT" call _key; "ENT" call _key;
        _r append [call _active, [_id, "getState", "currentMenu"] call tre_sys_data_fnc_dataEvent];
        ["EXTERNAL_POWER"] call tre_sys_prc117f_fnc_changeMenu;
        "9" call _key; "ENT" call _key;
        _r append [[_id, "getState", "pgm_pa_mode"] call tre_sys_data_fnc_dataEvent, [_id, "pgm_pa_mode"] call tre_sys_data_fnc_getScratchData, [_id, "getState", "currentMenu"] call tre_sys_data_fnc_dataEvent];
        // PRE UP skips the inactive preset, and stays when no other is active
        private _channels = [_id, "getState", "channels"] call tre_sys_data_fnc_dataEvent;
        private _here = { [_id, "getCurrentChannel"] call tre_sys_data_fnc_dataEvent };
        [_id, "setCurrentChannel", 98] call tre_sys_data_fnc_dataEvent;
        _r pushBack ([1] call tre_sys_prc117f_fnc_nextActiveChannel);
        [_id, "setCurrentChannel", 1] call tre_sys_data_fnc_dataEvent;
        _r pushBack ([-1] call tre_sys_prc117f_fnc_nextActiveChannel);
        { _x setVariable ["active", false] } forEach _channels;
        _r pushBack ([1] call tre_sys_prc117f_fnc_nextActiveChannel);
        { _x setVariable ["active", true] } forEach _channels;
    };
    closeDialog 0; _r
}, [_id]] call skd_fnc_on;
["active before, after choosing NO, menu, PA mode used, PA mode chosen, menu", _r] call skd_fnc_evidence;
[[_r select 1, _r select 3], "==", [false, "BYPASS"], "active in list, PA mode"] call skd_fnc_expect;
[_r select [6, 3], "==", [1, 98, 1], "next preset up from 99, down from 2, and with all of them inactive (preset 1 is inactive)"] call skd_fnc_expect;
