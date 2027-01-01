// @check MENU-10 The PRC-117F only saves a power confirmed with ENT
// @setups sp
// @tags radios menus
// @timeout 50
private _id = ["p1", { call skd_lib_radio; "ACRE_PRC117F" call T_give }, [], 20] call skd_fnc_on;
private _r = ["p1", {
    params ["_id"]; private _r = [];
    isNil { [_id] call tre_sys_radio_fnc_openRadio }; sleep 0.3;
    private _key = { [_this, controlNull, 0] call tre_sys_prc117f_fnc_onButtonPress };
    private _power = { (([_id, "getState", "channels"] call tre_sys_data_fnc_dataEvent) select ([_id, "getCurrentChannel"] call tre_sys_data_fnc_dataEvent)) getVariable "power" };
    isNil {
        _r pushBack (call _power);
        ["PGM_NORM_LOS"] call tre_sys_prc117f_fnc_changeMenu;
        private _menu = tre_sys_prc117f_Menus getVariable "pgm_norm_los";
        private _items = (_menu select { _x isEqualType [] && {count _x > 3} }) select 0;
        [_id, "setState", ["menuSelection", _items findIf { (_x select 1) isEqualTo "PWR" }]] call tre_sys_data_fnc_dataEvent;
        "ENT" call _key;
        _r pushBack (call _power);
        "6" call _key; _r pushBack (call _power);
        "6" call _key; _r pushBack (call _power);
        "CLR" call _key; _r pushBack (call _power);
        // the same with ENT
        ["PGM_NORM_LOS"] call tre_sys_prc117f_fnc_changeMenu;
        [_id, "setState", ["menuSelection", _items findIf { (_x select 1) isEqualTo "PWR" }]] call tre_sys_data_fnc_dataEvent;
        "ENT" call _key; "6" call _key; "6" call _key; "ENT" call _key; _r pushBack (call _power);
    };
    closeDialog 0; _r
}, [_id]] call skd_fnc_on;
["power: start, menu open, one step, two steps, after CLR", _r] call skd_fnc_evidence;
[_r select 4, "==", _r select 0, "power after leaving without ENT"] call skd_fnc_expect;
[_r select 5, "!=", _r select 0, "power after two steps and ENT"] call skd_fnc_expect;
