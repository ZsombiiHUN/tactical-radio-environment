#include "script_component.hpp"
/*
 * Author: TRE
 * Reading, marks and bar on the screen of the DF-2, on the weapon and on the open panel.
 *
 * Arguments:
 * 0: Reading, 0 to 999 <NUMBER>
 * 1: Switched on and in the hands <BOOL>
 *
 * Return Value:
 * None
 *
 * Example:
 * [612, true] call tre_sys_beacon_fnc_renderFinder
 *
 * Public: No
 */

disableSerialization;
params ["_reading", "_on"];
private _texture = uiNamespace getVariable [QGVAR(screenDisplay), displayNull];
private _panel = findDisplay PANEL_ID;
if (isNull _panel || {_panel getVariable [QGVAR(tx), false]}) then { _panel = displayNull };

private _lit = _on && GVAR(lamp);
private _glass = [QPATHTOF(data\df2_glass_off_co.paa), QPATHTOF(data\df2_glass_on_co.paa)] select _lit;
// The weapon's screen glows by itself, so without the backlight the picture has to get dark with the daylight
private _shade = [0.01 max (0.7 * sunOrMoon * (1 - 0.35 * overcast)), 1 - 0.2 * sunOrMoon] select _lit;
private _flash = _reading >= 995 && {GVAR(attenuation) < 60} && {(diag_tickTime mod 1) < 0.5};
private _null = GVAR(nullNow);
private _count = ceil (_reading / 999 * DF_STEPS);
private _mark = ceil ((([GVAR(maximum), GVAR(minimum)] select _null) select 0) / 999 * DF_STEPS) - 1;
private _texts = [
    [102, GVAR(frequency) toFixed 3],
    [103, [format ["ATT %1", GVAR(attenuation)], "FULL"] select _flash],
    [104, ["PEAK", "NULL"] select _null],
    [105, str _reading],
    [106, format ["MAX %1", (str (1000 + (GVAR(maximum) select 0))) select [1, 3]]],
    [107, format ["MIN %1", (str (1000 + (GVAR(minimum) select 0))) select [1, 3]]]
];
private _knobs = [
    [IDC_VOLUME, format [QPATHTOF(data\df2_volume_%1_ca.paa), GVAR(volume)]],
    [IDC_ATT, format [QPATHTOF(data\df2_att_%1_ca.paa), GVAR(attenuation) / 20]]
];
if (!ACRE_MAP_LOADED) then { _texts set [3, [105, "WAIT"]] };

{
    private _display = _x;
    if (!isNull _display) then {
        if (isNull (_display displayCtrl 100) && {_display == _texture}) then { [_display, 0, 0, 1, SCREEN_PART, true] call FUNC(drawScreen) };
        private _dim = [1, _shade] select (_display == _texture);
        private _picture = _display displayCtrl 101;
        if (ctrlText _picture != _glass) then { _picture ctrlSetText _glass };
        _picture ctrlSetTextColor [_dim, _dim, _dim, 1];
        (LCD_PAPER select _lit) params ["_r", "_g", "_b"];
        (_display displayCtrl 100) ctrlSetBackgroundColor [_r * _dim, _g * _dim, _b * _dim, 1];
        if (_on isNotEqualTo (_display getVariable [QGVAR(shown), true])) then {
            _display setVariable [QGVAR(shown), _on];
            { _x ctrlShow _on } forEach (_display getVariable [QGVAR(ink), []]);
        };
        if (_on) then {
            {
                _x params ["_idc", "_text"];
                [_display displayCtrl _idc, _text] call FUNC(writeScreen);
            } forEach _texts;
            for "_i" from 0 to (DF_STEPS - 1) do {
                (_display displayCtrl (110 + _i)) ctrlShow (_i < _count || {_i == _mark});
            };
        };
        {
            _x params ["_idc", "_picture"];
            private _ctrl = _display displayCtrl _idc;
            if (ctrlText _ctrl != _picture) then { _ctrl ctrlSetText _picture };
        } forEach _knobs;
        if (_display == _texture) then { displayUpdate _display };
    };
} forEach [_texture, _panel];

if (isNull _panel) exitWith {};
(_panel displayCtrl IDC_BATTERY) ctrlSetTextColor ([[0, 0, 0, 0], [0.35, 1, 0.25, 1]] select _on);
