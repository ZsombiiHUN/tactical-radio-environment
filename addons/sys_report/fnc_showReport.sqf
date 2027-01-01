#include "script_component.hpp"
/*
 * Author: TRE contributors
 * Shows the radio report in a window, selected and ready to copy, and writes it to the RPT file.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * None
 *
 * Example:
 * [] call tre_sys_report_fnc_showReport
 *
 * Public: No
 */

if (!GVAR(enabled)) exitWith {
    systemChat LLSTRING(disabled);
};
if (!isNull (uiNamespace getVariable [QGVAR(display), displayNull])) exitWith {};

private _lines = [] call FUNC(buildReport);
{
    diag_log text _x;
} forEach _lines;

private _display = (findDisplay 46) createDisplay "RscDisplayEmpty";
if (isNull _display) exitWith {
    systemChat LLSTRING(inLog);
};
uiNamespace setVariable [QGVAR(display), _display];

private _x0 = safeZoneX + 0.15 * safeZoneW;
private _y0 = safeZoneY + 0.12 * safeZoneH;
private _width = 0.7 * safeZoneW;
private _height = 0.76 * safeZoneH;
private _row = 0.04 * safeZoneH;

private _back = _display ctrlCreate ["RscText", -1];
_back ctrlSetPosition [_x0, _y0, _width, _height];
_back ctrlSetBackgroundColor [0.05, 0.05, 0.05, 0.95];
_back ctrlCommit 0;

private _help = _display ctrlCreate ["RscText", -1];
_help ctrlSetPosition [_x0, _y0, _width, _row];
_help ctrlSetText LLSTRING(help);
_help ctrlCommit 0;

private _edit = _display ctrlCreate ["RscEditMulti", 100];
_edit ctrlSetPosition [_x0 + 0.01 * safeZoneW, _y0 + _row, _width - 0.02 * safeZoneW, _height - 2.5 * _row];
_edit ctrlSetFontHeight (0.018 * safeZoneH);
_edit ctrlCommit 0;
private _text = _lines joinString endl;
_edit ctrlSetText _text;
ctrlSetFocus _edit;
_edit ctrlSetTextSelection [0, count _text];

private _close = _display ctrlCreate ["RscButton", 101];
_close ctrlSetPosition [_x0 + _width - 0.11 * safeZoneW, _y0 + _height - 1.25 * _row, 0.1 * safeZoneW, _row];
_close ctrlSetText localize "str_disp_close";
_close ctrlAddEventHandler ["ButtonClick", {
    params ["_control"];
    (ctrlParent _control) closeDisplay 2;
}];
_close ctrlCommit 0;
