#include "script_component.hpp"
/*
 * Author: TRE
 * The DF-2: the full panel with keys, or the small readout while walking. Positions on the 128 x 256 picture, 1 unit
 * is 1 mm. fnc_renderFinder fills in the screen.
 *
 * Arguments:
 * 0: Display <DISPLAY>
 * 1: Full panel with keys (true) or small readout (false) <BOOL>
 *
 * Return Value:
 * None
 *
 * Example:
 * [_display, true] call tre_sys_beacon_fnc_drawPanel
 *
 * Public: No
 */

disableSerialization;
params ["_display", "_interactive"];
private _sy = safeZoneH * ([0.55, 0.94] select _interactive) / 256;
private _sx = 0.75 * _sy;
private _left = if (_interactive) then {0.5 - 64 * _sx} else {safeZoneX + safeZoneW - 130 * _sx};
private _top = if (_interactive) then {0.5 - 128 * _sy} else {safeZoneY + safeZoneH * 0.35};

private _create = {
    params ["_class", "_id", "_xPos", "_yPos", "_w", "_h", ["_size", 0]];
    private _ctrl = _display ctrlCreate [_class, _id];
    _ctrl ctrlSetPosition [_left + _xPos * _sx, _top + _yPos * _sy, _w * _sx, _h * _sy];
    if (_size > 0) then {_ctrl ctrlSetFontHeight (_size * _sy)};
    _ctrl ctrlCommit 0;
    _ctrl
};
(["RscPicture", 100, 0, 0, 128, 256] call _create) ctrlSetText QPATHTOF(df2_ca.paa);
["RscPicture", 101, 36.4, 101.06, 55.2, 25.88] call _create;
private _led = ["RscPicture", 105, 32.4, 93.5, 4, 4] call _create;
_led ctrlSetText "\a3\ui_f\data\map\markers\military\dot_CA.paa";

// Screen, in pixels of 128 x 60 over the glass
private _dot = 55.2 / 128;
_display setVariable [QGVAR(screen), [_left + 36.4 * _sx, _top + 101.06 * _sy, _dot * _sx, _dot * _sy]];
private _ink = [];
private _bar = {
    params ["_id", "_x", "_y", "_w", "_h"];
    private _ctrl = [QGVAR(bar), _id, 36.4 + _x * _dot, 101.06 + _y * _dot, _w * _dot, _h * _dot] call _create;
    _ctrl ctrlSetBackgroundColor LCD_INK;
    _ink pushBack _ctrl;
    _ctrl
};
// _x is the left edge, middle or right edge (_align 0, 1, 2) of the letters, _y their top
private _write = {
    params ["_id", "_text", "_x", "_y", ["_align", 0], ["_scale", 1]];
    private _ctrl = [QGVAR(text), _id, 36.4, 101.06, 1, 1, 12 * _scale * _dot] call _create;
    _ctrl setVariable [QGVAR(place), [_x, _y, _align, _scale]];
    _ctrl ctrlSetTextColor LCD_INK;
    _ink pushBack _ctrl;
    [_ctrl, _text] call FUNC(writeScreen);
    _ctrl
};
private _paper = [];
[-1, 0, 0, 128, 11] call _bar;
_paper pushBack ([102, "", 3, 2] call _write);
_paper pushBack ([103, "", 101, 2, 2] call _write);
{ _paper pushBack (([-1] + _x) call _bar) } forEach [[108, 2, 16, 1], [108, 8, 16, 1], [108, 3, 1, 5], [123, 3, 1, 5], [124, 4, 2, 3], [110, 4, 3, 3], [114, 4, 3, 3], [118, 4, 3, 3]];
[104, "", 60, 15, 2, 2] call _write;
[106, "DBM", 64, 22] call _write;
[107, "", 64, 15, 1, 2] call _write;
[-1, "VOL", 124, 14, 2] call _write;
[108, "", 124, 23, 2] call _write;
{ ([-1] + _x) call _bar } forEach [[2, 33, 124, 1], [2, 40, 124, 1], [2, 34, 1, 6], [125, 34, 1, 6]];
for "_i" from 0 to (DF_STEPS - 1) do { [110 + _i, 4 + _i * 4, 35, 3, 4] call _bar };
for "_i" from 0 to 6 do { [150 + _i, 64, 44, 1, 2] call _bar };
for "_i" from 0 to 2 do { [160 + _i, "", 64, 51, 1] call _write };
[-1, 64, 43, 1, 6] call _bar;
[-1, 53, 49, 22, 11] call _bar;
_paper pushBack ([109, "", 64, 51, 1] call _write);
_display setVariable [QGVAR(ink), _ink];
_display setVariable [QGVAR(paper), _paper];
if (!_interactive) exitWith {};

{
    _x params ["_key", "_xPos", "_yPos", "_tip"];
    private _button = [QGVAR(key), 200 + _forEachIndex, _xPos - 7.6, _yPos - 5.2, 15.2, 10.4] call _create;
    _button ctrlSetTooltip _tip;
    _button buttonSetAction format ["['%1'] call %2", _key, QFUNC(button)];
} forEach [
    ["power", 46.6, 148.1, "Switch receiver on or off"],
    ["mhz", 64, 148.1, "Switch 121.5 / 243 MHz"],
    ["volume", 81.4, 148.1, "Tone volume | Mute / Low / High"],
    ["attenuate", 46.6, 161.9, "Reduce sensitivity | 0 / 20 / 40 dB"],
    ["peak", 64, 161.9, "Toggle four-second peak hold"],
    ["lamp", 81.4, 161.9, "Toggle display backlight"]
];
private _close = [QGVAR(key), 210, 26, 242, 76, 12, 8] call _create;
_close ctrlSetText "ESC   /   CLOSE";
_close ctrlSetBackgroundColor [0.04, 0.05, 0.05, 0.85];
_close buttonSetAction "closeDialog 0";
