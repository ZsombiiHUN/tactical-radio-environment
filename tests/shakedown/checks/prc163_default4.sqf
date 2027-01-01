// @check MENU-14 The PRC-163 accepts the frequencies of its default4 preset
// @setups sp
// @tags radios menus
private _r = ["p1", {
    private _ch = (["ACRE_PRC163", "default4"] call tre_sys_data_fnc_getPresetData) getVariable "channels";
    private _bad = _ch select { private _f = _x getVariable "frequencyrx"; !([0, _f] call tre_sys_prc163_fnc_validFrequency) && {!([1, _f] call tre_sys_prc163_fnc_validFrequency)} };
    private _works = _bad select { private _f = _x getVariable "frequencyrx"; [0, _f] call tre_sys_prc163_fnc_isInBand };
    [count _ch, count _bad, count _works, _bad select [0, 3] apply { _x getVariable "frequencyrx" }, tre_sys_prc163_bandLimits]
}] call skd_fnc_on;
["channels, refused when entered, of those the radio does work on, examples, real band limits", _r] call skd_fnc_evidence;
[_r select 2, "==", 0, "frequencies the radio works on but refuses in PGM"] call skd_fnc_expect;
