// @check PANEL-01 PRC-163: every page and menu fits the display, every control lies on the picture, the keys work
// @setups sp
// @tags radios menus
// @timeout 60
private _r = ["p1", {
    if (isNull unitBackpack player) then { player addBackpack "B_Carryall_khk" };
    player addItemToBackpack "ACRE_PRC163";
    private _id = "";
    private _end = diag_tickTime + 15;
    waitUntil {
        _id = (([player] call tre_sys_core_fnc_getGear) select { "acre_prc163_id_" in toLower _x }) param [0, ""];
        (_id != "" && {[_id] call tre_sys_data_fnc_isRadioInitialized}) || {diag_tickTime > _end}
    };
    private _r = [_id != ""];
    [_id, "openGui"] call tre_sys_data_fnc_interactEvent;
    private _panel = findDisplay 31630;
    _r pushBack !isNull _panel;
    T_page = [];
    T_bad = [];
    // Every text on show, in display pixels: 232 by 133
    private _look = {
        params ["_name"];
        (ctrlPosition (_panel displayCtrl 10)) params ["_gx", "_gy", "_gw", "_gh"];
        private _shown = [];
        for "_i" from 20 to 62 do {
            private _ctrl = _panel displayCtrl _i;
            private _text = ctrlText _ctrl;
            if (ctrlShown _ctrl && {_text != ""}) then {
                (ctrlPosition _ctrl) params ["_x", "_y", "_w"];
                _x = (_x - _gx) / _gw * 232 + 12;
                _w = _w / _gw * 232 - 24;
                _shown pushBack [_i, _text, round _x, round (_x + _w)];
                if (_x < 2 || {_x + _w > 230}) then { T_bad pushBack [_name, _text, round _x, round (_x + _w)] };
            };
        };
        // A row and its value must not run into each other
        for "_i" from 52 to 56 do {
            private _row = _shown select { (_x select 0) == _i };
            private _value = _shown select { (_x select 0) == _i + 5 };
            if (_row isNotEqualTo [] && {_value isNotEqualTo []} && {(_row select 0 select 3) > (_value select 0 select 2)}) then { T_bad pushBack [_name, "overlap", _row, _value] };
        };
        T_page pushBack [_name, count _shown];
    };
    private _keys = { { [_x] call tre_sys_prc163_fnc_onButtonPress } forEach _this };

    private _all = (allControls _panel) select { ctrlType _x == 1 };
    private _face = ctrlPosition ((allControls _panel) select 0);
    private _places = _all apply { ctrlPosition _x };
    private _misplaced = 0;
    {
        _x params ["_x1", "_y1", "_w1", "_h1"];
        if (_x1 < _face select 0 || {_y1 < _face select 1} || {_x1 + _w1 > (_face select 0) + (_face select 2)} || {_y1 + _h1 > (_face select 1) + (_face select 3)}) then { _misplaced = _misplaced + 1 };
        private _i = _forEachIndex;
        {
            _x params ["_x2", "_y2", "_w2", "_h2"];
            if (_forEachIndex > _i && {_x1 < _x2 + _w2} && {_x2 < _x1 + _w1} && {_y1 < _y2 + _h2} && {_y2 < _y1 + _h1}) then { _misplaced = _misplaced + 1 };
        } forEach _places;
    } forEach _places;
    _r pushBack [count _all, _misplaced];

    ["home 1"] call _look;
    ["RIGHT"] call _keys; ["home 2"] call _look;
    ["LEFT", "0"] call _keys; ["freq"] call _look;
    ["0"] call _keys; ["gps"] call _look;
    ["0", "5"] call _keys; ["zero"] call _look;
    ["CLR", "ENT", "7"] call _keys; ["goto"] call _look;
    ["ENT"] call _keys;
    private _preset = [_id, "getCurrentChannel"] call tre_sys_data_fnc_dataEvent;
    ["7"] call _keys;
    for "_i" from 1 to 6 do { [format ["opt %1", _i]] call _look; ["9"] call _keys };
    {
        private _row = _forEachIndex;
        for "_i" from 1 to (_x select 1) do { ["9"] call _keys };
        ["ENT"] call _keys; [_x select 0] call _look;
        ["LEFT"] call _keys;
        for "_i" from 1 to (_x select 1) do { ["6"] call _keys };
    } forEach [["audio", 0], ["power", 1], ["display", 2], ["lock", 3], ["bands", 4], ["info", 5]];
    // Backlight through the list: DISPLAY, BACKLIGHT, one up from HIGH to LOW
    ["9", "9", "ENT", "ENT", "6"] call _keys; ["light"] call _look;
    ["ENT"] call _keys;
    private _light = ([_id, "getState", "panelLight"] call tre_sys_data_fnc_dataEvent) param [0, -1];
    if (_light isEqualType []) then { _light = _light param [0, -1] };
    ["CLR", "CLR", "8", "1", "2", "ENT"] call _keys;
    for "_i" from 1 to 11 do {
        [format ["pgm %1", _i]] call _look;
        ["ENT"] call _keys; [format ["pgm field %1", _i]] call _look;
        ["LEFT", "9"] call _keys;
    };
    // RX FREQ of preset 12 to 46.5, then a value outside the bands
    ["9", "ENT", "4", "6", "+", "5"] call _keys; ["typing"] call _look;
    ["ENT"] call _keys;
    private _frequency = ([_id, "getChannelData", 11] call tre_sys_data_fnc_dataEvent) getVariable "frequencyRX";
    ["ENT", "9", "9", "9", "ENT"] call _keys; ["invalid"] call _look;
    private _error = tre_sys_prc163_error != "";
    ["CLR", "LEFT", "LEFT", "LEFT", "LEFT"] call _keys;
    ["VOL"] call _keys;
    _r pushBack [_preset, _light, _frequency, _error, tre_sys_prc163_menu];
    _r append [T_bad, count T_page];
    // Turn both knobs to one end and back: every position has its own picture
    private _turn = {
        params ["_knob", "_idc", "_steps"];
        for "_i" from 1 to 20 do { [_knob, 1] call tre_sys_prc163_fnc_onButtonPress };
        private _seen = [ctrlText (_panel displayCtrl _idc)];
        for "_i" from 1 to _steps do {
            [_knob, 0] call tre_sys_prc163_fnc_onButtonPress;
            _seen pushBackUnique ctrlText (_panel displayCtrl _idc);
        };
        [count _seen, { !fileExists _x } count _seen]
    };
    _r pushBack [["VOL", 63, 12] call _turn, ["PRE", 64, 17] call _turn];
    closeDialog 0;
    _r
}, [], 40] call skd_fnc_on;
["radio, panel, controls, keys, texts off the display, pages", _r] call skd_fnc_evidence;
[_r select [0, 2], "==", [true, true], "the radio works and its panel opens"] call skd_fnc_expect;
[_r select 2, "==", [18, 0], "controls, and how many are misplaced"] call skd_fnc_expect;
[_r select 3, "==", [6, 1, 46.5, true, ""], "preset 7, low backlight, 46.5 MHz, a refused value, back on HOME"] call skd_fnc_expect;
[_r select 4, "==", [], "texts that leave the display or overlap"] call skd_fnc_expect;
[_r select 6, "==", [[11, 0], [16, 0]], "knob pictures seen, and how many of them are missing"] call skd_fnc_expect;
