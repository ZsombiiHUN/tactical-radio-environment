#include "script_component.hpp"
// Positions on the 128 x 256 orthographic plate, 1 unit is 1 mm on the DF-2 and 0.75 mm on the RB-2.
// Both the compact readout and the full-size instrument share one layout.
disableSerialization;
params ["_display", "_tx", "_interactive"];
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
private _plate = ["RscPicture", 100, 0, 0, 128, 256] call _create;
_plate ctrlSetText ([QPATHTOF(df2_ca.paa), QPATHTOF(rb2_ca.paa)] select _tx);
private _window = [[35.8, 100.8, 56.4, 26.4], [34.4, 90.4, 59.2, 27.2]] select _tx;
_window params ["_lcdX", "_lcdY", "_lcdW", "_lcdH"];
[QGVAR(readout), 101, _lcdX, _lcdY, _lcdW, _lcdH] call _create;
[QGVAR(readout), 102, _lcdX, _lcdY + 0.6, _lcdW, 6.4, 5.8] call _create;
[QGVAR(readout), 103, _lcdX, _lcdY + 6.6, _lcdW, 9.6, 9] call _create;
[QGVAR(readout), 104, _lcdX, _lcdY + 19.8, _lcdW, 6.4, 5.8] call _create;
private _led = ["RscPicture", 105] + ([[32.4, 93.5, 4, 4], [62.7, 39.3, 8, 8]] select _tx) call _create;
_led ctrlSetText "\a3\ui_f\data\map\markers\military\dot_CA.paa";
for "_i" from 0 to (DF_STEPS - 1) do {
    [QGVAR(readout), 110 + _i, _lcdX + 2 + (_lcdW - 4) / DF_STEPS * _i, _lcdY + 16.4, (_lcdW - 4) / DF_STEPS * 0.78, 3] call _create;
};
if (!_interactive) exitWith {};

private _buttons = if (_tx) then {
    [
        ["arm", 44, 145.1, 17.9, 12, "Arm for five seconds"],
        ["sos", 64, 164.8, 50, 8.6, "Send distress signal or stop transmitting"],
        ["test", 64, 145.1, 17.9, 12, "Display and lamp test. No transmission."],
        ["mhz", 84, 145.1, 17.9, 12, "Switch 121.5 / 243 MHz in standby"]
    ]
} else {
    [
        ["power", 46.6, 148.1, 15.2, 10.4, "Switch receiver on or off"],
        ["mhz", 64, 148.1, 15.2, 10.4, "Switch 121.5 / 243 MHz"],
        ["volume", 81.4, 148.1, 15.2, 10.4, "Tone volume | Mute / Low / High"],
        ["attenuate", 46.6, 161.9, 15.2, 10.4, "Reduce sensitivity | 0 / 20 / 40 dB"],
        ["peak", 64, 161.9, 15.2, 10.4, "Toggle four-second peak hold"],
        ["lamp", 81.4, 161.9, 15.2, 10.4, "Toggle display backlight"]
    ]
};
{
    _x params ["_key", "_xPos", "_yPos", "_w", "_h", "_tip"];
    private _button = [QGVAR(key), 200 + _forEachIndex, _xPos - _w / 2, _yPos - _h / 2, _w, _h] call _create;
    _button ctrlSetTooltip _tip;
    _button buttonSetAction format ["['%1',%2] call %3", _key, _tx, QFUNC(button)];
} forEach _buttons;
private _close = [QGVAR(key), 210, 26, 242, 76, 12, 8] call _create;
_close ctrlSetText "ESC   /   CLOSE";
_close ctrlSetBackgroundColor [0.04, 0.05, 0.05, 0.85];
_close buttonSetAction "closeDialog 0";
