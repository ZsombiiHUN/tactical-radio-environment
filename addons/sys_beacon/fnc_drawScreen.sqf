#include "script_component.hpp"
/*
 * Author: TRE
 * Lays out the screen of the DF-2 on a display: 128 by 60 pixels with a narrow margin. Used twice, for the texture on the
 * weapon in the hands and for the panel. fnc_renderFinder fills it in.
 *
 * Arguments:
 * 0: Display <DISPLAY>
 * 1: Left <NUMBER>
 * 2: Top <NUMBER>
 * 3: Width <NUMBER>
 * 4: Height <NUMBER>
 * 5: On the weapon: also the tops of its two knobs, in the free part of the texture (world.py, lcd_face) <BOOL> (default: false)
 *
 * Return Value:
 * None
 *
 * Example:
 * [_display, 0, 0, 1, 1] call tre_sys_beacon_fnc_drawScreen
 *
 * Public: No
 */

disableSerialization;
params ["_display", "_left", "_top", "_width", "_height", ["_knobs", false]];
private _dotW = _width / SCREEN_COLUMNS;
private _dotH = _height / SCREEN_ROWS;
private _originX = _left + (SCREEN_COLUMNS - 128) / 2 * _dotW;
private _originY = _top + (SCREEN_ROWS - 60) / 2 * _dotH;
_display setVariable [QGVAR(screen), [_originX, _originY, _dotW, _dotH]];

private _ink = [];
private _bar = {
    params ["_id", "_x", "_y", "_w", "_h"];
    private _ctrl = _display ctrlCreate [QGVAR(bar), _id];
    _ctrl ctrlSetPosition [_originX + _x * _dotW, _originY + _y * _dotH, _w * _dotW, _h * _dotH];
    _ctrl ctrlSetBackgroundColor LCD_INK;
    _ctrl ctrlCommit 0;
    _ink pushBack _ctrl;
    _ctrl
};
// _x is the left edge, middle or right edge (_align 0, 1, 2) of the letters, _y their top
private _write = {
    params ["_id", "_text", "_x", "_y", ["_align", 0], ["_scale", 1]];
    private _ctrl = _display ctrlCreate [QGVAR(text), _id];
    _ctrl ctrlSetFontHeight (12 * _scale * _dotH);
    _ctrl ctrlSetTextColor LCD_INK;
    _ctrl setVariable [QGVAR(place), [_x, _y, _align, _scale]];
    _ink pushBack _ctrl;
    [_ctrl, _text] call FUNC(writeScreen);
};

private _paper = _display ctrlCreate [QGVAR(bar), 100];
_paper ctrlSetPosition [_left, _top, _width, _height];
_paper ctrlCommit 0;
private _glass = _display ctrlCreate ["RscPicture", 101];
_glass ctrlSetPosition [_originX, _originY, 128 * _dotW, 60 * _dotH];
_glass ctrlCommit 0;

[102, "", 3, 3] call _write;
[103, "", 73, 3, 1] call _write;
[104, "", 125, 3, 2] call _write;
[-1, 2, 13, 124, 1] call _bar;
[105, "", 3, 18, 0, 3] call _write;
[106, "", 125, 18, 2] call _write;
[107, "", 125, 29, 2] call _write;
{ ([-1] + _x) call _bar } forEach [[2, 43, 124, 1], [2, 55, 124, 1], [2, 44, 1, 11], [125, 44, 1, 11]];
for "_i" from 0 to (DF_STEPS - 1) do { [110 + _i, 4 + _i * 4, 46, 3, 8] call _bar };
if (_knobs) then {
    {
        private _knob = _display ctrlCreate ["RscPicture", _x];
        _knob ctrlSetPosition [0.25 * _forEachIndex, 0.5, 0.25, 0.25];
        _knob ctrlCommit 0;
    } forEach [IDC_VOLUME, IDC_ATT];
};
_display setVariable [QGVAR(ink), _ink];
_display setVariable [QGVAR(shown), true];
