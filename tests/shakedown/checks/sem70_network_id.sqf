// @check MENU-04 The SEM 70 shows the network ID of the selected memory slot
// @setups sp
// @tags radios menus
// @timeout 50
private _id = ["p1", { call skd_lib_radio; "ACRE_SEM70" call T_give }, [], 20] call skd_fnc_on;
private _r = ["p1", {
    params ["_id"]; private _r = [];
    isNil { [_id] call tre_sys_radio_fnc_openRadio }; sleep 0.3;
    // The digits are pictures, such as 3char_6.paa
    private _shown = { private _d = findDisplay 31532; private _n = 0; { private _t = ctrlText (_d displayCtrl _x); _n = 10 * _n + parseNumber (_t select [(_t find "char_") + 5, 1]) } forEach [302, 304, 305]; _n };
    private _used = { ([_id, "getCurrentChannelData"] call tre_sys_data_fnc_dataEvent) getVariable "networkID" };
    isNil {
        [controlNull, 1] call tre_sys_sem70_fnc_onFunctionKnobTurn; // manual -> automatic
        private _render = { [findDisplay 31532] call tre_sys_sem70_fnc_renderDisplay };
        call _render; _r pushBack [call _shown, call _used];
        [6, 2, 3] call tre_sys_sem70_fnc_setNetworkID; call _render;
        _r pushBack [call _shown, call _used];
        [controlNull, 0] call tre_sys_sem70_fnc_onMemorySlotKnobTurn; call _render;
        _r pushBack [call _shown, call _used];
    };
    closeDialog 0;
    _r
}, [_id]] call skd_fnc_on;
["[shown, used] at the start, after turning the knobs to 623, after the next memory slot", _r] call skd_fnc_evidence;
[(_r select 1) select 0, "==", (_r select 1) select 1, "control: same after turning the network knobs"] call skd_fnc_expect;
[(_r select 2) select 0, "==", (_r select 2) select 1, "shown and used network ID in the next slot"] call skd_fnc_expect;
