// @check BEACON-01 RB-2 and DF-2: a placed beacon stands on the ground, the knob, lamp and every button work and lie on the picture
// @setups sp
// @tags beacon
// @timeout 60
private _r = ["p1", {
    private _r = [];
    if (backpack player == "") then { player addBackpack "B_AssaultPack_rgr" };
    { if !(_x in items player) then { player addItem _x } } forEach ["TRE_EmergencyBeacon", "TRE_DirectionFinder"];
    _r pushBack ("TRE_EmergencyBeacon" in items player && {"TRE_DirectionFinder" in items player});

    private _station = createVehicle ["TRE_BeaconStation", player getPos [2, getDir player], [], 0, "CAN_COLLIDE"];
    (0 boundingBoxReal _station) params ["_min", "_max"];
    _r pushBack [(_max select 2) - (_min select 2), (_station modelToWorld [0, 0, _min select 2]) select 2];
    deleteVehicle _station;

    private _press = {
        private _panel = findDisplay 843027;
        private _ctrl = (allControls _panel) select { ctrlIDC _x >= 200 && {ctrlIDC _x < 210} && {(format ["['%1']", _this]) in (buttonAction _x)} };
        if (_ctrl isEqualTo []) exitWith { false };
        call compile buttonAction (_ctrl select 0);
        true
    };
    // every button inside the picture, none overlapping
    private _placed = {
        private _panel = findDisplay 843027;
        (ctrlPosition (_panel displayCtrl 100)) params ["_px", "_py", "_pw", "_ph"];
        private _all = ((allControls _panel) select { ctrlIDC _x >= 200 && {ctrlIDC _x < 210} }) apply { ctrlPosition _x };
        private _bad = 0;
        {
            _x params ["_x1", "_y1", "_w1", "_h1"];
            if (_x1 < _px || {_y1 < _py} || {_x1 + _w1 > _px + _pw} || {_y1 + _h1 > _py + _ph}) then { _bad = _bad + 1 };
            private _i = _forEachIndex;
            {
                _x params ["_x2", "_y2", "_w2", "_h2"];
                if (_forEachIndex > _i && {_x1 < _x2 + _w2} && {_x2 < _x1 + _w1} && {_y1 < _y2 + _h2} && {_y2 < _y1 + _h1}) then { _bad = _bad + 1 };
            } forEach _all;
        } forEach _all;
        [count _all, _bad]
    };
    private _mode = { private _i = tre_sys_beacon_sources findIf { (_x select 0) == player && {_x select 4} }; if (_i < 0) then { [0, []] } else { [tre_sys_beacon_sources select _i select 6, tre_sys_beacon_sources select _i select 1] } };
    // Mouse on a place of a panel with knobs
    private _mouse = { params ["_idc", "_button", "_down"]; [_button, _down] call ((findDisplay 843027 displayCtrl _idc) getVariable "tre_sys_gui_code") };
    private _knob = { ctrlText (findDisplay 843027 displayCtrl 121) };

    // RB-2
    [true] call tre_sys_beacon_fnc_openPanel;
    sleep 0.3;
    _r pushBack (call _placed);
    private _tx = [];
    [200, 0, true] call _mouse; sleep 0.4; [200, 0, false] call _mouse; sleep 0.9; _tx pushBack (call _mode);      // a short click does not leave OFF
    [200, 0, true] call _mouse; sleep 2.2; [200, 0, false] call _mouse; _tx pushBack (call _mode);                // held
    private _pictures = [call _knob];
    for "_i" from 1 to 2 do { [200, 0, true] call _mouse; sleep 0.8; _tx pushBack (call _mode); _pictures pushBackUnique (call _knob) };
    [200, 0, true] call _mouse; sleep 0.8; _tx pushBack (call _mode);                                             // the knob stops at 3-BCN
    for "_i" from 1 to 3 do { [200, 1, true] call _mouse }; sleep 0.9; _tx pushBack (call _mode);                 // back to OFF in one go
    _pictures pushBackUnique (call _knob);
    _r pushBack _tx;
    _r pushBack [count _pictures, { !fileExists _x } count _pictures];
    [201, 0, true] call _mouse;
    _r pushBack [tre_sys_beacon_testUntil > diag_tickTime, call _mode];
    closeDialog 0;
    sleep 0.3;
    // lamp: 2-BCN one green blink, 406 four, red without sky, 3-BCN both
    private _blinks = {
        params ["_mode", "_sky"];
        private _last = 0;
        private _seen = [];
        for "_i" from 0 to 299 do {
            private _lamp = [_mode, _i / 100, _sky] call tre_sys_beacon_fnc_lampState;
            if (_lamp != _last && {_lamp > 0}) then { _seen pushBack _lamp };
            _last = _lamp;
        };
        _seen
    };
    _r pushBack ([[0, true], [1, true], [2, true], [2, false], [3, true]] apply { _x call _blinks });

    // DF-2
    if (tre_sys_beacon_receiverActive) then { [] call tre_sys_beacon_fnc_toggleReceiver };
    [false] call tre_sys_beacon_fnc_openPanel;
    sleep 0.3;
    _r pushBack (call _placed);
    private _rx = [];
    "power" call _press; _rx pushBack tre_sys_beacon_receiverActive;
    {
        _x params ["_key", "_variable"];
        private _old = missionNamespace getVariable _variable;
        _key call _press;
        _rx pushBack (_old isNotEqualTo (missionNamespace getVariable _variable));
    } forEach [["mhz", "tre_sys_beacon_frequency"], ["volume", "tre_sys_beacon_volume"], ["attenuate", "tre_sys_beacon_attenuation"],
        ["peak", "tre_sys_beacon_peakHold"], ["lamp", "tre_sys_beacon_lamp"]];
    // Letters and bars lie on the glass
    sleep 0.3;
    private _panel = findDisplay 843027;
    (ctrlPosition (_panel displayCtrl 101)) params ["_gx", "_gy", "_gw", "_gh"];
    private _screen = (_panel getVariable "tre_sys_beacon_ink") select { ctrlShown _x && {ctrlIDC _x < 0 || {ctrlIDC _x >= 110 && {ctrlIDC _x < 160}}} && {ctrlText _x == ""} };
    private _off = _screen select {
        (ctrlPosition _x) params ["_x1", "_y1", "_w1", "_h1"];
        _x1 < _gx - 0.001 || {_y1 < _gy - 0.001} || {_x1 + _w1 > _gx + _gw + 0.001} || {_y1 + _h1 > _gy + _gh + 0.001}
    };
    private _screenTexts = [102, 107, 108, 109] apply { ctrlText (_panel displayCtrl _x) };
    "power" call _press; _rx pushBack tre_sys_beacon_receiverActive;
    _r pushBack _rx;
    _r pushBack [count _screen > 20, count _off, _screenTexts select [0, 3], count (_screenTexts select 3)];
    closeDialog 0;
    _r
}, [], 40] call skd_fnc_on;
["items, height, RB-2 layout, modes, pictures, test, lamp, DF-2 layout, buttons, screen", _r] call skd_fnc_evidence;
[_r select 0, "==", true, "both items carried"] call skd_fnc_expect;
[_r select 1 select 0, "~=", [0.25, 0.04], "height of the RB-2 model in metres"] call skd_fnc_expect;
[_r select 1 select 1, "~=", [0, 0.01], "height of its base above the ground"] call skd_fnc_expect;
[_r select 2, "==", [2, 0], "RB-2: places to click, and how many are misplaced"] call skd_fnc_expect;
[_r select 3, "==", [[0, []], [1, [121.5, 243]], [2, []], [3, [121.5, 243]], [3, [121.5, 243]], [0, []]], "RB-2: short click, held, two steps on, at the end, back to OFF"] call skd_fnc_expect;
[_r select 4, "==", [4, 0], "knob pictures seen, and how many of them are missing"] call skd_fnc_expect;
[_r select 5, "==", [true, [0, []]], "TEST lights the lamp and sends nothing"] call skd_fnc_expect;
[_r select 6, "==", [[], [1], [1, 1, 1, 1], [2, 2, 2, 2], [1, 1, 1, 1, 1]], "lamp: OFF, 2-BCN, 406, 406 without sky, 3-BCN"] call skd_fnc_expect;
[_r select 7, "==", [6, 0], "DF-2 buttons, and how many are misplaced"] call skd_fnc_expect;
[_r select 8, "==", [true, true, true, true, true, true, false], "DF-2: PWR, MHZ, VOL, ATT, PEAK, LT, PWR"] call skd_fnc_expect;
[_r select 9 select 0, "==", true, "DF-2: bars and ticks are drawn"] call skd_fnc_expect;
[_r select 9 select 1, "==", 0, "DF-2: bars and ticks beside the glass"] call skd_fnc_expect;
[_r select 9 select 3, "==", 3, "DF-2: heading has three digits"] call skd_fnc_expect;
