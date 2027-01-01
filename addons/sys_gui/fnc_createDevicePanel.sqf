#include "script_component.hpp"
/*
 * Author: TRE
 * Draws a device with knobs: its square panel picture, pictures on top of it (knobs, lamps) and places to click.
 *
 * Arguments:
 * 0: Display <DISPLAY>
 * 1: Panel picture <STRING>
 * 2: Pictures on top: [[IDC, [left, top, width, height] on the panel (0 to 1), picture], ...] <ARRAY>
 * 3: Places to click: [[IDC, [left, top, width, height], tooltip, code], ...], the code gets [mouse button, pressed] <ARRAY>
 *
 * Return Value:
 * None
 *
 * Example:
 * [_display, "panel_ca.paa", [[10, [0.4, 0.1, 0.2, 0.2], "knob_0_ca.paa"]], [[20, [0.4, 0.1, 0.2, 0.2], "Mode", {systemChat str _this}]]] call tre_sys_gui_fnc_createDevicePanel
 *
 * Public: No
 */

disableSerialization;
params ["_display", "_panel", "_pictures", "_buttons"];

// As high as the screen: the picture shows a part of the device, and its edge would look cut off
private _height = safeZoneH;
private _width = 0.75 * _height;
private _create = {
    params ["_class", "_idc", "_rect"];
    _rect params ["_x", "_y", "_w", "_h"];
    private _ctrl = _display ctrlCreate [_class, _idc];
    _ctrl ctrlSetPosition [0.5 + (_x - 0.5) * _width, 0.5 + (_y - 0.5) * _height, _w * _width, _h * _height];
    _ctrl ctrlCommit 0;
    _ctrl
};

(["RscPicture", 100, [0, 0, 1, 1]] call _create) ctrlSetText _panel;
{
    _x params ["_idc", "_rect", "_picture"];
    (["RscPicture", _idc, _rect] call _create) ctrlSetText _picture;
} forEach _pictures;
{
    _x params ["_idc", "_rect", "_tooltip", "_code"];
    private _ctrl = [QGVAR(deviceButton), _idc, _rect] call _create;
    _ctrl ctrlSetTooltip _tooltip;
    _ctrl setVariable [QGVAR(code), _code];
    _ctrl ctrlAddEventHandler ["MouseButtonDown", {
        params ["_ctrl", "_button"];
        [_button, true] call (_ctrl getVariable QGVAR(code));
    }];
    _ctrl ctrlAddEventHandler ["MouseButtonUp", {
        params ["_ctrl", "_button"];
        [_button, false] call (_ctrl getVariable QGVAR(code));
    }];
} forEach _buttons;
