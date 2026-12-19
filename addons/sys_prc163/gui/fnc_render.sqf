#include "..\script_component.hpp"
/*
 * Author: TRE contributors
 * Refresh the three LCD pages and panel menus.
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
_glass ctrlShow _on;
private _home = _on && {GVAR(menu) == "" && {GVAR(page) == 0}};
for "_i" from IDC_ROW_FIRST to IDC_ROW_LAST do {
    private _show = switch (true) do {
        case (_i in [IDC_LCD_BACKLIGHT, IDC_LCD_GRID]): {_on};
        case (_i in [IDC_CLOCK, IDC_CROSSBAND, IDC_SOFT_LEFT, IDC_MESSAGE, IDC_SOFT_RIGHT, IDC_BANNER]): {_on};
        case (_i >= IDC_LINE_FIRST && {_i <= IDC_LINE_LAST}): {_on && {!_home}};
        default {_home}; // HOME page, hatches included (the one on the tab in focus is hidden again below)
    };
    (_display displayCtrl _i) ctrlShow _show;
};
if (!_on) exitWith {};

private _light = [0.42, 0.7, 1] select PANEL_STATE(_radioId,"panelLight",LIGHT_DEFAULT);
_glass ctrlSetTextColor [_light, _light, _light, 1];
(_display displayCtrl IDC_LCD_GRID) ctrlSetTextColor [_light, _light, _light, 1]; // the grid dims with the backlight
private _receivers = [_radioId, "getState", "receivers"] call EFUNC(sys_data,dataEvent);
private _focus = [_radioId, "getState", "focus"] call EFUNC(sys_data,dataEvent);
private _receiver = _receivers select _focus;
private _channels = _receivers apply {
    [_radioId, "getChannelData", _x select RX_CHANNEL] call EFUNC(sys_data,dataEvent)
};
private _data = _channels select _focus;
private _zero = PANEL_STATE(_radioId,"zeroized",false);
private _locked = PANEL_STATE(_radioId,"panelLocked",false);
private _zulu = PANEL_STATE(_radioId,"panelZulu",false);
private _clock = [_zulu] call FUNC(clock);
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
private _write = {
    params ["_first", "_texts"];
    {
        (_display displayCtrl (_first + _forEachIndex)) ctrlSetText _x;
    } forEach _texts;
};
[IDC_CLOCK, [_clock, "XB:" + localize LSTRING(off)]] call _write;
// A lone message sits in the middle of its box; with a banner below it, the two share the box.
private _messageCtrl = _display displayCtrl IDC_MESSAGE;
private _messageY = [LCD_MESSAGE_Y, LCD_MESSAGE_Y_BANNER] select (_banner != "");
_messageCtrl ctrlSetPositionY ((ctrlPosition _glass select 1) + (ctrlPosition _glass select 3) * _messageY / 96);
_messageCtrl ctrlCommit 0;
[IDC_SOFT_LEFT, [
    [_names select 0, localize LSTRING(back)] select _inMenu,
    _message,
    [_names select 1, localize LSTRING(select)] select _inMenu,
    _banner
]] call _write;

if (_inMenu) exitWith {[IDC_LINE_FIRST, [_radioId] call FUNC(menuRows)] call _write};
if (GVAR(page) == 1) exitWith {
    private _rows = [localize LSTRING(freq)];
    {
        private _preset = (_receivers select _forEachIndex) select RX_CHANNEL;
        _rows pushBack format [localize LSTRING(freqLine), _names select _forEachIndex, [_preset + 1, 2] call CBA_fnc_formatNumber,
            HASH_GET(_x,"power"), [localize LSTRING(off), localize LSTRING(on)] select (HASH_GET(_x,"squelch") > 0)];
        _rows pushBack format [localize LSTRING(freqPair), HASH_GET(_x,"frequencyRX") toFixed 5, HASH_GET(_x,"frequencyTX") toFixed 5];
    } forEach _channels;
    [IDC_LINE_FIRST, _rows] call _write;
};
if (GVAR(page) == 2) exitWith {
    [IDC_LINE_FIRST, [localize LSTRING(gps), "", format [localize LSTRING(grid), mapGridPosition acre_player], "",
        _clock + " " + ([localize LSTRING(local), localize LSTRING(utc)] select _zulu)]] call _write;
};

private _ink = [0.07, 0.08, 0.075, 0.9];
{
    private _tab = _display displayCtrl (IDC_TAB_FIRST + _forEachIndex);
    private _crypto = _display displayCtrl (IDC_TAB_CRYPTO_FIRST + _forEachIndex);
    private _active = _focus == _forEachIndex;
    private _textColor = [_ink, [0.78, 0.8, 0.74, 1]] select _active;
    _tab ctrlSetBackgroundColor ([[0, 0, 0, 0], _ink] select _active);
    _tab ctrlSetTextColor _textColor;
    _tab ctrlSetText "VULOS";
    _crypto ctrlSetTextColor _textColor;
    _crypto ctrlSetText (["PT", "CT"] select (HASH_GET(_x,"encryption") == 1));
    // The gap between VULOS and PT/CT holds the hatch box (HatchOne/HatchTwo) on the tab not in focus.
    (_display displayCtrl (IDC_HATCH_FIRST + _forEachIndex)) ctrlShow !_active;
} forEach _channels;

private _tx = SCRATCH_GET_DEF(_radioId,"PTTDown",false) && {SCRATCH_GET_DEF(_radioId,"txReceiver",-1) == _focus};
private _key = RECEIVER_KEY(_radioId,_focus);
private _rx = SCRATCH_GET_DEF(_key,"rxSquelchOpen",false);
private _strength = switch (true) do {
    case _tx: {1};
    case _rx: {SCRATCH_GET_DEF(_key,"receivingSignal",0)};
    default {0};
};
private _width = (ctrlPosition _glass select 2) / 160;
{
    private _bar = _display displayCtrl (_x select 0);
    _bar ctrlSetPositionW (_width * (_x select 1));
    _bar ctrlCommit 0;
} forEach [[IDC_LCD_VOLUME, 23 * (_receiver select RX_VOLUME)], [IDC_LCD_METER, 26 * (0 max _strength min 1)]];
private _ear = [localize LSTRING(left), localize LSTRING(both), localize LSTRING(right)] select ((_receiver select RX_EAR) + 1);
private _tone = if (HASH_GET(_data,"squelch") == 0) then {localize LSTRING(off)} else {
    [localize LSTRING(sql), localize LSTRING(tone)] select (HASH_GET(_data,"CTCSSRx") > 0)
};
private _tek = if (_zero || {HASH_GET(_data,"encryption") == 0}) then {"--"} else {str HASH_GET(_data,"TEK")};
[IDC_MODULE, [
    localize LSTRING(mm), format [localize LSTRING(vol), _ear], "VULOS " + _tone + " -----",
    format ["%1-%2", [(_receiver select RX_CHANNEL) + 1, 2] call CBA_fnc_formatNumber, HASH_GET(_data,"description") select [0, 10]],
    if (_tx) then {QPATHTOF(data\dir_tx_ca.paa)} else {["", QPATHTOF(data\dir_rx_ca.paa)] select _rx},
    "LOS", "VOC", HASH_GET(_data,"modulation"), "---", _tek,
    "TYPE", "TRF", "MOD", "CHAN", "KEY"
]] call _write;
