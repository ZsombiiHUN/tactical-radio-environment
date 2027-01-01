// @check BEACON-01 RB-2 and DF-2: a placed beacon stands on the ground, every panel button works and lies on the picture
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
        private _ctrl = (allControls _panel) select { ctrlIDC _x >= 200 && {ctrlIDC _x < 210} && {(format ["['%1',", _this]) in (buttonAction _x)} };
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
    private _live = { tre_sys_beacon_sources findIf { (_x select 0) == player && {_x select 3} && {_x select 4} } >= 0 };

    // RB-2
    [true] call tre_sys_beacon_fnc_openPanel;
    sleep 0.3;
    _r pushBack (call _placed);
    private _tx = [];
    "sos" call _press; sleep 0.3; _tx pushBack (call _live);                    // not armed: nothing is sent
    private _before = tre_sys_beacon_txFrequency;
    "mhz" call _press; _tx pushBack (tre_sys_beacon_txFrequency != _before);
    "test" call _press; _tx pushBack (tre_sys_beacon_testUntil > diag_tickTime);
    "arm" call _press; _tx pushBack (tre_sys_beacon_armedUntil > diag_tickTime);
    "sos" call _press; sleep 1; _tx pushBack (call _live);
    "sos" call _press; sleep 1; _tx pushBack (call _live);
    _r pushBack _tx;
    closeDialog 0;
    sleep 0.3;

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
    "power" call _press; _rx pushBack tre_sys_beacon_receiverActive;
    _r pushBack _rx;
    closeDialog 0;
    _r
}, [], 30] call skd_fnc_on;
["items, height, RB-2 layout and buttons, DF-2 layout and buttons", _r] call skd_fnc_evidence;
[_r select 0, "==", true, "both items carried"] call skd_fnc_expect;
[_r select 1 select 0, "~=", [0.25, 0.04], "height of the RB-2 model in metres"] call skd_fnc_expect;
[_r select 1 select 1, "~=", [0, 0.01], "height of its base above the ground"] call skd_fnc_expect;
[_r select 2, "==", [4, 0], "RB-2 buttons, and how many are misplaced"] call skd_fnc_expect;
[_r select 3, "==", [false, true, true, true, true, false], "RB-2: SOS unarmed, MHZ, TEST, ARM, SOS, SOS again"] call skd_fnc_expect;
[_r select 4, "==", [6, 0], "DF-2 buttons, and how many are misplaced"] call skd_fnc_expect;
[_r select 5, "==", [true, true, true, true, true, true, false], "DF-2: PWR, MHZ, VOL, ATT, PEAK, LT, PWR"] call skd_fnc_expect;
