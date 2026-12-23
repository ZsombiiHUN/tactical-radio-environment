#include "script_component.hpp"
/*
 * Author: TRE
 * Draws the lines and texts of the preview of an antenna mast. Draw3D event handler.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * None
 *
 * Example:
 * call tre_sys_gsa_fnc_drawPreview
 *
 * Public: No
 */

if (GVAR(previewSite) isEqualTo []) exitWith {};

GVAR(previewSite) params ["_position", "_reason", "_ropes", "_text", "_circle"];
private _free = _reason == "";
// Daylight overexposes lines: bright or mixed colours turn white
private _lineColour = [[0.3, 0, 0, 1], [0, 0.3, 0, 1]] select _free;
private _textColour = [[1, 0.15, 0.1, 1], [0.2, 1, 0.3, 1]] select _free;

{
    _x params ["_from", "_to"];
    drawLine3D [ASLToAGL _from, ASLToAGL _to, _lineColour, 8];
    // Outline on the ground between the stakes
    private _next = (_ropes select ((_forEachIndex + 1) % count _ropes)) select 1;
    drawLine3D [ASLToAGL (_to vectorAdd [0, 0, 0.05]), ASLToAGL (_next vectorAdd [0, 0, 0.05]), _lineColour, 5];
} forEach _ropes;

{
    if (_forEachIndex > 0) then {
        drawLine3D [ASLToAGL (_circle select (_forEachIndex - 1)), ASLToAGL _x, _lineColour, 4];
    };
} forEach _circle;

// Lines are lit like the ground and cannot be seen in the dark, icons can: mark the stakes and the circle with dots
if (getLighting select 1 < PREVIEW_DARK) then {
    private _dots = _ropes apply { [_x select 1, 0.6] };
    { if (_forEachIndex mod 3 == 0) then { _dots pushBack [_x, 0.35]; }; } forEach _circle;
    {
        _x params ["_dot", "_size"];
        drawIcon3D ["\a3\ui_f\data\map\markers\military\dot_ca.paa", _textColour, ASLToAGL _dot, _size, _size, 0];
    } forEach _dots;
};

drawIcon3D ["", _textColour, ASLToAGL (_position vectorAdd [0, 0, 1.4]), 0, 0, 0, _text, 2, 0.045, "RobotoCondensedBold", "center"];

private _spot = GVAR(previewSearch) select 2;
if (!_free && {_spot isNotEqualTo []}) then {
    private _label = format [localize LSTRING(previewSpot), round (GVAR(previewUnit) distance2D _spot)];
    drawLine3D [ASLToAGL _spot, ASLToAGL (_spot vectorAdd [0, 0, 3]), [0, 0.3, 0, 1], 10];
    drawIcon3D ["", [0.2, 1, 0.3, 1], ASLToAGL (_spot vectorAdd [0, 0, 3.2]), 0, 0, 0, _label, 2, 0.04, "RobotoCondensedBold", "center", true];
};
