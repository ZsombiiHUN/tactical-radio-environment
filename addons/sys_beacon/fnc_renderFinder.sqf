#include "script_component.hpp"
/*
 * Author: TRE
 * Ten times a second: reading, bar and compass strip on the screen of the DF-2, its lamp and its tone.
 *
 * Arguments:
 * 0: Display <DISPLAY>
 *
 * Return Value:
 * None
 *
 * Example:
 * [_display] call tre_sys_beacon_fnc_renderFinder
 *
 * Public: No
 */

disableSerialization;
params ["_display"];
private _on = GVAR(receiverActive);
private _paper = LCD_PAPER select (_on && GVAR(lamp));
private _glass = [QPATHTOF(data\df2_glass_off_co.paa), QPATHTOF(data\df2_glass_on_co.paa)] select (_on && GVAR(lamp));
private _glassCtrl = _display displayCtrl 101;
if (ctrlText _glassCtrl != _glass) then { _glassCtrl ctrlSetText _glass };
if (_on isNotEqualTo (_display getVariable [QGVAR(shown), true])) then {
    _display setVariable [QGVAR(shown), _on];
    _display setVariable [QGVAR(azimuth), -1]; // the compass hides some of its marks again
    { _x ctrlShow _on } forEach (_display getVariable QGVAR(ink));
};
if (!_on) exitWith { (_display displayCtrl 105) ctrlSetTextColor [0, 0, 0, 0] };
{
    // Bars have a background, letters do not
    if (ctrlText _x == "" && {ctrlIDC _x < 0}) then { _x ctrlSetBackgroundColor _paper } else { _x ctrlSetTextColor _paper };
} forEach (_display getVariable QGVAR(paper));

private _now = diag_tickTime;
private _heading = getDir player;
private _best = -1000;
{
    _x params ["_source", "_level"];
    if (alive _source) then {
        _best = _best max ([_level, (player getDir _source) - _heading] call FUNC(directionalLevel));
    };
} forEach GVAR(links);
_best = _best - GVAR(attenuation);
private _strength = linearConversion [DF_MIN, DF_MAX, _best, 0, 1, true];

private _header = format ["%1 MHZ", GVAR(frequency) toFixed 3];
if (_strength >= 1 && {GVAR(attenuation) < 40} && {(_now mod 2) < 1}) then { _header = "USE ATT" };
private _message = ["", "SEARCH"] select (_strength <= 0);
if (!ACRE_MAP_LOADED) then { _message = "LOADING" };
private _count = ceil (_strength * DF_STEPS);
private _mark = -1;
if (GVAR(peakHold) && {_count > 0}) then {
    if (_count >= GVAR(peak) || {_now > GVAR(peakUntil)}) then {
        GVAR(peak) = _count;
        GVAR(peakUntil) = _now + 4;
    };
    _mark = GVAR(peak) - 1;
};
private _azimuth = (round _heading) mod 360;
{
    _x params ["_idc", "_text"];
    [_display displayCtrl _idc, _text] call FUNC(writeScreen);
} forEach [
    [102, _header],
    [103, format ["%1A%2", ["", "P "] select GVAR(peakHold), GVAR(attenuation)]],
    [104, ["", str round _best] select (_message == "")],
    [106, ["", "DBM"] select (_message == "")],
    [107, _message],
    [108, ["MUTE", "LOW", "HIGH"] select GVAR(volume)],
    [109, (str (1000 + _azimuth)) select [1, 3]]
];
for "_i" from 0 to (DF_STEPS - 1) do {
    (_display displayCtrl (110 + _i)) ctrlShow (_i < _count || {_i == _mark});
};

// Compass strip: two pixels a degree, a tick every ten degrees and a number every thirty
if (_azimuth != (_display getVariable [QGVAR(azimuth), -1])) then {
    _display setVariable [QGVAR(azimuth), _azimuth];
    (_display getVariable QGVAR(screen)) params ["_screenX", "", "_dot", "_dotH"];
    private _first = 10 * ceil ((_azimuth - 31) / 10);
    private _label = 0;
    for "_i" from 0 to 6 do {
        private _angle = _first + 10 * _i;
        private _x = 64 + 2 * (_angle - _azimuth);
        private _tick = _display displayCtrl (150 + _i);
        private _shown = _x > 1 && {_x < 126};
        _tick ctrlShow _shown;
        if (_shown) then {
            _angle = (_angle + 360) mod 360;
            (ctrlPosition _tick) params ["", "_y", "_w"];
            _tick ctrlSetPosition [_screenX + _x * _dot, _y, _w, ([2, 4] select (_angle mod 30 == 0)) * _dotH];
            _tick ctrlCommit 0;
            // Next to the box with the heading, not under it
            if (_angle mod 30 == 0 && {_x > 9} && {_x < 119} && {abs (_x - 64) > 21} && {_label < 3}) then {
                private _ctrl = _display displayCtrl (160 + _label);
                _label = _label + 1;
                private _name = (str (1000 + _angle)) select [1, 3];
                if (_angle mod 90 == 0) then { _name = ["N", "E", "S", "W"] select (_angle / 90) };
                [_ctrl, _name, _x] call FUNC(writeScreen);
            };
        };
    };
    for "_i" from _label to 2 do { [_display displayCtrl (160 + _i), ""] call FUNC(writeScreen) };
};

(_display displayCtrl 105) ctrlSetTextColor ([[0, 0, 0, 0], [0.45, 1, 0.15, 0.85]] select (_strength > 0));
if (_strength > 0 && {GVAR(volume) > 0} && {_now >= GVAR(nextPulse)}) then {
    playSoundUI ["TRE_BeaconPulse", ([0, 0.12, 0.28] select GVAR(volume)) * (0.45 + 0.55 * _strength)];
    GVAR(nextPulse) = _now + 3.2 - 1.7 * _strength;
};
