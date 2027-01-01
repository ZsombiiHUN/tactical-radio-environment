// @check RJ1-01 RJ-1: switch and preset knob turn and jam the band of the preset, lamps, a broken preset, and it stops when dropped
// @setups sp
// @tags jamming
// @timeout 60
private _r = ["p1", {
    private _r = [];
    if (backpack player == "") then { player addBackpack "B_AssaultPack_rgr" };
    player addItem "TRE_SoldierJammer";
    _r pushBack ("TRE_SoldierJammer" in items player);
    private _mouse = { params ["_idc", "_button"]; [_button, true] call ((findDisplay 843028 displayCtrl _idc) getVariable "tre_sys_gui_code") };
    private _jams = { (values tre_sys_jamming_globalJammers) select { (_x select 0) == player } apply { [_x select 1, _x select 2, _x select 4] } };
    private _pictures = { [120, 121] apply { ctrlText (findDisplay 843028 displayCtrl _x) } };
    private _lamps = { [130, 131, 132, 133] apply { (ctrlTextColor (findDisplay 843028 displayCtrl _x)) select 3 } };

    _r pushBack (call tre_sys_jamming_fnc_soldierPanel);
    sleep 0.2;
    private _seen = [];
    private _steps = [];
    _seen append (call _pictures);
    [200, 0] call _mouse; sleep 0.2; _steps pushBack [(call _lamps) isEqualTo [1, 1, 1, 1], call _jams];           // STBY: lamp test, nothing sent
    sleep 1; _steps pushBack [call _lamps, call _jams];
    { _seen pushBackUnique _x } forEach (call _pictures);
    [200, 0] call _mouse; sleep 0.8; _steps pushBack [call _jams];                                                  // JAM on preset 1
    { _seen pushBackUnique _x } forEach (call _pictures);
    private _tx = []; for "_i" from 1 to 12 do { _tx pushBackUnique ((call _lamps) select 1); sleep 0.1 };
    _steps pushBack (count _tx);
    for "_i" from 1 to 4 do { [201, 0] call _mouse; sleep 0.15; { _seen pushBackUnique _x } forEach (call _pictures) };
    sleep 0.8; _steps pushBack [call _jams];                                                                        // straight to preset 5
    private _old = tre_sys_jamming_soldierPreset4;
    tre_sys_jamming_soldierPreset4 = "88";
    [201, 1] call _mouse; sleep 0.9; _steps pushBack [(call _lamps) select 3, call _jams];                          // not a band: FAULT, silent
    tre_sys_jamming_soldierPreset4 = _old;
    sleep 1.2; _steps pushBack [(call _lamps) select 3, call _jams];
    _r pushBack _steps;
    _r pushBack [count _seen, { !fileExists _x } count _seen];
    player removeItem "TRE_SoldierJammer";
    sleep 1.5;
    _r pushBack [isNull findDisplay 843028, call _jams, tre_sys_jamming_soldierSwitch];
    _r pushBack (["30-88", "88-30", "20-88", "30-600", "", "a-b", "30 - 88", "30.5-31"] apply {
        tre_sys_jamming_soldierPreset4 = _x;
        [4] call tre_sys_jamming_fnc_soldierBand
    });
    tre_sys_jamming_soldierPreset4 = _old;
    _r
}, [], 40] call skd_fnc_on;
["item, opened, steps, pictures, after losing it, bands", _r] call skd_fnc_evidence;
[_r select [0, 2], "==", [true, true], "carried, and its panel opens"] call skd_fnc_expect;
(_r select 2) params ["_lampTest", "_standby", "_jam", "_blink", "_preset5", "_broken", "_repaired"];
[_lampTest, "==", [true, []], "STBY: all lamps light up, nothing is sent"] call skd_fnc_expect;
[_standby, "==", [[1, 0, 0, 0], []], "STBY: only PWR stays on"] call skd_fnc_expect;
[_jam, "==", [[[10, [30, 88], true]]], "JAM: 10 W on preset 1"] call skd_fnc_expect;
[_blink, "==", 2, "TX blinks"] call skd_fnc_expect;
[_preset5, "==", [[[10, [30, 512], true]]], "preset 5, one jammer only"] call skd_fnc_expect;
[_broken, "==", [1, []], "a preset that is no band: FAULT, nothing is sent"] call skd_fnc_expect;
[_repaired, "==", [0, [[10, [400, 512], true]]], "the setting is right again"] call skd_fnc_expect;
[_r select 3, "==", [8, 0], "knob pictures seen, and how many of them are missing"] call skd_fnc_expect;
[_r select 4, "==", [true, [], 0], "without the item: panel closed, jammer gone, switch off"] call skd_fnc_expect;
[_r select 5, "==", [[30, 88], [], [], [], [], [], [30, 88], [30.5, 31]], "bands that are accepted"] call skd_fnc_expect;
