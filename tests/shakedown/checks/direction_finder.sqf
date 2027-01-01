// @check BEACON-03 DF-2 in the hands: PEAK is highest and NULL lowest towards the beacon, attenuator, jammer, panel and holster
// @setups sp
// @tags beacon
// @timeout 90
private _r = ["p1", {
    private _r = [];
    tre_sys_beacon_reflections = false;
    removeAllWeapons player;
    player addWeapon "TRE_DirectionFinder";
    player selectWeapon "TRE_DirectionFinder";
    player switchMove "AmovPercMstpSrasWpstDnon";
    tre_sys_beacon_volume = 1; tre_sys_beacon_attenuation = 0; tre_sys_beacon_nullMode = false; tre_sys_beacon_frequency = 243;
    private _beacon = createVehicle ["TRE_BeaconStation", player getPos [100, 60], [], 0, "CAN_COLLIDE"];
    private _jammer = createVehicle ["Land_Portable_generator_F", player getPos [60, 200], [], 0, "CAN_COLLIDE"];
    [_beacon] call tre_api_fnc_addBeacon;
    sleep 4;

    // Reading with the boom this many degrees to the right of a target
    private _aim = {
        params ["_target", "_offset"];
        for "_i" from 1 to 4 do {
            private _boom = player weaponDirection "TRE_DirectionFinder";
            player setDir (getDir player + (player getDir _target) + _offset - ((_boom select 0) atan2 (_boom select 1)));
            sleep 0.3;
        };
        sleep 0.5;
        tre_sys_beacon_smoothed
    };
    private _sweep = { params ["_target", "_offsets"]; _offsets apply { [_target, _x] call _aim } };
    _r pushBack [tre_sys_beacon_receiverActive, count allControls (uiNamespace getVariable ["tre_sys_beacon_screenDisplay", displayNull]) > 40];
    _r pushBack ([_beacon, [0, 60, 120, 180]] call _sweep);
    private _full = [_beacon, 0] call _aim;
    ["att", 1] call tre_sys_beacon_fnc_button;
    _r pushBack (_full - ([_beacon, 0] call _aim));
    ["att", -1] call tre_sys_beacon_fnc_button;
    ["mode"] call tre_sys_beacon_fnc_button;
    _r pushBack ([_beacon, [0, 10, 40, -40, 180]] call _sweep);
    ["mode"] call tre_sys_beacon_fnc_button;

    // A jammer on 243 MHz pulls the peak to itself, 121.5 is free
    private _id = [_jammer, 100, [242.9, 243.1], [], false, 1, true] call tre_api_fnc_addJammer;
    sleep 6;
    _r pushBack ([_jammer, [0, 180]] call _sweep);
    ["mhz"] call tre_sys_beacon_fnc_button;
    sleep 4;
    _r pushBack ([[_beacon, 0] call _aim, [_jammer, 0] call _aim]);
    [_id] call tre_api_fnc_removeJammer;
    deleteVehicle _jammer;

    // Panel: places inside the picture, every one works, pictures exist
    private _opened = [false] call tre_sys_beacon_fnc_openPanel;
    sleep 0.5;
    private _panel = findDisplay 843027;
    private _bad = 0;
    (ctrlPosition (_panel displayCtrl 100)) params ["_px", "_py", "_pw", "_ph"];
    for "_i" from 200 to 204 do {
        (ctrlPosition (_panel displayCtrl _i)) params ["_x", "_y", "_w", "_h"];
        if (_w <= 0 || {_x < _px} || {_y < _py} || {_x + _w > _px + _pw} || {_y + _h > _py + _ph}) then { _bad = _bad + 1 };
    };
    private _state = { [tre_sys_beacon_volume, tre_sys_beacon_attenuation, tre_sys_beacon_nullMode, tre_sys_beacon_frequency, tre_sys_beacon_lamp] };
    private _seen = [];
    {
        private _old = call _state;
        [0, true] call (_panel displayCtrl _x getVariable "tre_sys_gui_code");
        private _new = call _state;
        _seen pushBack ([0, 1, 2, 3, 4] select { (_old select _x) isNotEqualTo (_new select _x) });
    } forEach [200, 201, 202, 203, 204];
    private _missing = 0;
    { for "_i" from 0 to 3 do { if !(fileExists format ["z\tre\addons\sys_beacon\data\df2_%1_%2_ca.paa", _x, _i]) then { _missing = _missing + 1 } } } forEach ["volume", "att"];
    sleep 0.3;
    _r pushBack [_opened, _bad, _seen, _missing, [102, 103, 104] apply { ctrlText (_panel displayCtrl _x) }];
    closeDialog 0;

    // Away from the hands it is deaf and dark
    player action ["SwitchWeapon", player, player, 100];
    sleep 4;
    _r pushBack [currentWeapon player, tre_sys_beacon_receiverActive, tre_sys_beacon_finderLinks];
    [_beacon] call tre_api_fnc_removeBeacon;
    deleteVehicle _beacon;
    _r
}, [], 80] call skd_fnc_on;
["on, peak 0/60/120/180, 20 dB, null 0/10/40/-40/180, jammed 0/180, 121.5 beacon/jammer, panel, holster", _r] call skd_fnc_evidence;
_r params ["_on", "_peak", "_att", "_null", "_jam", "_free", "_panel", "_away"];
[_on, "==", [true, true], "switched on when taken in the hands, screen on the weapon drawn"] call skd_fnc_expect;
[_peak select 0 > 200 && {_peak select 0 > _peak select 1} && {_peak select 1 > _peak select 2} && {_peak select 2 > _peak select 3}, "==", true, "PEAK: highest towards the beacon, less the further it points away"] call skd_fnc_expect;
[_att, "~=", [250, 25], "20 dB of attenuator"] call skd_fnc_expect;
[_null select 0 < (_null select 1) && {_null select 1 < (_null select 2)} && {(_null select 2) - (_null select 0) > 150}, "==", true, "NULL: lowest towards the beacon"] call skd_fnc_expect;
[abs ((_null select 2) - (_null select 3)) < 40, "==", true, "NULL: the same on both sides"] call skd_fnc_expect;
[(_null select 4) < (_null select 1), "==", true, "NULL: also quiet with the back to the beacon"] call skd_fnc_expect;
[_jam select 0 > (_jam select 1), "==", true, "a jammer on 243 MHz is strongest in its own direction"] call skd_fnc_expect;
[_free select 0 > (_free select 1), "==", true, "on 121.5 MHz the beacon is strongest again"] call skd_fnc_expect;
[_panel select [0, 4], "==", [true, 0, [[0], [1], [2], [3], [4]], 0], "panel: opened, misplaced, what each place changes, missing pictures"] call skd_fnc_expect;
[_panel select 4, "==", ["243.000", "ATT 20", "NULL"], "panel: letters on the screen"] call skd_fnc_expect;
[_away, "==", ["", false, []], "holstered: off"] call skd_fnc_expect;
