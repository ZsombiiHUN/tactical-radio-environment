#include "..\script_component.hpp"
/*
 * Author: TRE contributors
 * Draw the display: the HOME, FREQ and GPS/TIME pages and the panel menus. All positions are in display pixels.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * None
 *
 * Example:
 * [] call tre_sys_prc163_fnc_render
 *
 * Public: No
 */

disableSerialization;
private _display = PANEL_DISPLAY;
private _radioId = GVAR(currentRadioId);
if (isNull _display || {_radioId isEqualTo ""}) exitWith {};

private _on = ([_radioId, "getOnOffState"] call EFUNC(sys_data,dataEvent)) == 1;
private _glass = _display displayCtrl IDC_LCD_BACKLIGHT;
private _home = _on && {GVAR(menu) == "" && {GVAR(page) == 0}};
for "_i" from IDC_LCD_BACKLIGHT to IDC_ENTRY do {
    (_display displayCtrl _i) ctrlShow (switch (true) do {
        case (_i in [IDC_LCD_VOLUME, IDC_LCD_METER, IDC_DIRECTION]): {_home};
        case (_i in [IDC_LCD_CURSOR, IDC_LCD_TRACK, IDC_LCD_THUMB]): {false}; // shown again below for a list
        case (_i < IDC_TAB_CRYPTO_FIRST): {_on};
        case (_i < IDC_TITLE): {_home};
        default {_on && {!_home}};
    });
};

// The knobs turn with the channel in focus, also while the radio is off: volume 0 (off) to 10, preset FP (0) to 15
private _receivers = [_radioId, "getState", "receivers"] call EFUNC(sys_data,dataEvent);
private _focus = [_radioId, "getState", "focus"] call EFUNC(sys_data,dataEvent);
private _receiver = _receivers select _focus;
private _volume = [0, 1 max round (10 * (_receiver select RX_VOLUME)) min 10] select _on;
(_display displayCtrl IDC_KNOB_VOLUME) ctrlSetText format [QPATHTOF(data\knobs\volume_%1_ca.paa), _volume];
(_display displayCtrl IDC_KNOB_PRESET) ctrlSetText format [QPATHTOF(data\knobs\preset_%1_ca.paa), (_receiver select RX_SELECTOR) min 15];
if (!_on) exitWith {};

(ctrlPosition _glass) params ["_glassX", "_glassY", "_glassW", "_glassH"];
private _dotW = _glassW / LCD_WIDTH;
private _dotH = _glassH / LCD_HEIGHT;
// Bar or picture over a rectangle of pixels
private _place = {
    params ["_idc", "_x", "_y", "_w", "_h"];
    private _ctrl = _display displayCtrl _idc;
    _ctrl ctrlSetPosition [_glassX + _x * _dotW, _glassY + _y * _dotH, _w * _dotW, _h * _dotH];
    _ctrl ctrlCommit 0;
};
// Text whose capitals start at pixel row _y. _x is its left edge (_align 0), middle (1) or right edge (2).
private _write = {
    params ["_idc", "_text", "_x", "_y", ["_align", 0], ["_large", false], ["_inverted", false]];
    private _ctrl = _display displayCtrl _idc;
    _ctrl ctrlSetText _text;
    if (_text == "") exitWith {};
    private _cell = [6, 9] select _large;
    private _width = _cell * count toArray _text;
    private _left = _x - ([0, floor ((_width - 1) / 2), _width - 1] select _align);
    // The control is wider and higher than its centred text, which would be cut off otherwise
    [_idc, _left - 12, _y - ([6, 9] select _large), _width + 24, [18, 30] select _large] call _place;
    _ctrl ctrlSetTextColor ([[LCD_INK], [LCD_PAPER]] select _inverted);
};

private _light = [0.5, 0.74, 1] select PANEL_STATE(_radioId,"panelLight",LIGHT_DEFAULT);
_glass ctrlSetTextColor [_light, _light, _light, 1];
(_display displayCtrl IDC_LCD_GRID) ctrlSetTextColor [_light, _light, _light, 1]; // the grid dims with the backlight
private _channels = _receivers apply {
    [_radioId, "getChannelData", _x select RX_CHANNEL] call EFUNC(sys_data,dataEvent)
};
private _data = _channels select _focus;
private _zero = PANEL_STATE(_radioId,"zeroized",false);
private _locked = PANEL_STATE(_radioId,"panelLocked",false);
private _clock = [PANEL_STATE(_radioId,"panelZulu",false)] call FUNC(clock);
private _names = [localize LSTRING(m1), localize LSTRING(m2)];
private _inMenu = GVAR(menu) != "";
private _message = switch (true) do {
    case _locked: {localize LSTRING(locked)};
    case _inMenu: {_names select _focus};
    case (GVAR(message) != ""): {GVAR(message)};
    case (!([_focus, HASH_GET(_data,"frequencyRX")] call FUNC(isInBand))): {localize LSTRING(band)};
    case ((_receiver select RX_SELECTOR) == 0): {localize LSTRING(fp)};
    default {format [localize LSTRING(pre), _receiver select RX_SELECTOR]};
};
private _banner = if (_zero) then {localize LSTRING(zero)} else {""};
if (_locked && {!_zero}) then {_banner = localize LSTRING(unlock)};

(_display displayCtrl IDC_LCD_FRAME) ctrlSetText (if (_home) then {
    [QPATHTOF(data\lcd_home1_ca.paa), QPATHTOF(data\lcd_home2_ca.paa)] select _focus
} else {
    QPATHTOF(data\lcd_page_ca.paa)
});
[IDC_CROSSBAND, "XB:" + localize LSTRING(off), 6, 4] call _write;
[IDC_CLOCK, _clock, 116, 4, 1] call _write;
[IDC_SOFT_LEFT, [_names select 0, localize LSTRING(back)] select _inMenu, 28, 109, 1] call _write;
[IDC_SOFT_RIGHT, [_names select 1, localize LSTRING(select)] select _inMenu, 205, 109, 1] call _write;
// A lone message sits in the middle of its box; with a banner below it, the two share the box.
[IDC_MESSAGE, _message, 116, [108, 102] select (_banner != ""), 1] call _write;
[IDC_BANNER, _banner, 116, 114, 1] call _write;

if (!_home) exitWith {
    ([_radioId, _focus, _receivers, _channels] call FUNC(menuRows)) params ["_title", "_corner", "_lines", "_values", ["_cursor", -1], ["_scroll", []], ["_entry", ""]];
    [IDC_TITLE, _title, 10, 18, 0, false, true] call _write;
    [IDC_CORNER, _corner, 222, 18, 2, false, true] call _write;
    for "_i" from 0 to (LCD_ROWS - 1) do {
        private _y = 31 + _i * 13;
        [IDC_LINE_FIRST + _i, _lines param [_i, ""], 12, _y, 0, false, _i == _cursor] call _write;
        [IDC_LINE_VALUE_FIRST + _i, _values param [_i, ""], 213, _y, 2, false, _i == _cursor] call _write;
    };
    [IDC_ENTRY, _entry, 54, 55, 0, true] call _write;
    if (_cursor >= 0) then {
        [IDC_LCD_CURSOR, 8, 29 + _cursor * 13, 209, 11] call _place;
        (_display displayCtrl IDC_LCD_CURSOR) ctrlShow true;
    };
    if (_scroll isNotEqualTo []) then {
        _scroll params ["_first", "_total"];
        private _height = round (64 * LCD_ROWS / _total);
        [IDC_LCD_TRACK, 221, 29, 1, 64] call _place;
        [IDC_LCD_THUMB, 220, 29 + round ((64 - _height) * _first / (_total - LCD_ROWS)), 3, _height] call _place;
        (_display displayCtrl IDC_LCD_TRACK) ctrlShow true;
        (_display displayCtrl IDC_LCD_THUMB) ctrlShow true;
    };
};

{
    [IDC_TAB_CRYPTO_FIRST + _forEachIndex, ["PT", "CT"] select (HASH_GET(_x,"encryption") == 1), [83, 168] select _forEachIndex, 20, 2] call _write;
} forEach _channels;

private _tx = SCRATCH_GET_DEF(_radioId,"PTTDown",false) && {SCRATCH_GET_DEF(_radioId,"txReceiver",-1) == _focus};
private _key = RECEIVER_KEY(_radioId,_focus);
private _rx = SCRATCH_GET_DEF(_key,"rxSquelchOpen",false);
private _strength = switch (true) do {
    case _tx: {1};
    case _rx: {SCRATCH_GET_DEF(_key,"receivingSignal",0)};
    default {0};
};
[IDC_LCD_VOLUME, 45, 35, round (30 * (_receiver select RX_VOLUME)), 7] call _place;
[IDC_LCD_METER, 179, 50, round (40 * (0 max _strength min 1)), 7] call _place;
(_display displayCtrl IDC_DIRECTION) ctrlSetText (if (_tx) then {QPATHTOF(data\dir_tx_ca.paa)} else {["", QPATHTOF(data\dir_rx_ca.paa)] select _rx});
[IDC_DIRECTION, 166, 49, 9, 9] call _place;

private _ear = [localize LSTRING(left), localize LSTRING(both), localize LSTRING(right)] select ((_receiver select RX_EAR) + 1);
private _tone = if (HASH_GET(_data,"squelch") == 0) then {localize LSTRING(off)} else {
    [localize LSTRING(sql), localize LSTRING(tone)] select (HASH_GET(_data,"CTCSSRx") > 0)
};
_tone = "VULOS " + _tone;
if (count _tone < 18) then {_tone = _tone + " -----"}; // long translations need the whole row
private _tek = if (_zero || {HASH_GET(_data,"encryption") == 0}) then {"--"} else {str HASH_GET(_data,"TEK")};
[IDC_EAR, format [localize LSTRING(vol), _ear], 10, 35] call _write;
[IDC_WAVEFORM, _tone, 82, 35] call _write;
[IDC_CHANNEL, format ["%1-%2", [(_receiver select RX_CHANNEL) + 1, 2] call CBA_fnc_formatNumber, HASH_GET(_data,"description") select [0, 10]], 10, 48, 0, true] call _write;
private _columns = [30, 74, 118, 163, 205];
{
    [IDC_VALUE_FIRST + _forEachIndex, _x, _columns select _forEachIndex, 65, 1, true] call _write;
} forEach ["LOS", "VOC", HASH_GET(_data,"modulation"), "---", _tek];
{
    [IDC_LABEL_FIRST + _forEachIndex, _x, _columns select _forEachIndex, 82, 1] call _write;
} forEach ["TYPE", "TRF", "MOD", "CHAN", "KEY"];
