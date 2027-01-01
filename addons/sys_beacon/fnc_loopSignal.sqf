#include "script_component.hpp"
/*
 * Author: TRE
 * Strength of one transmitter through the crossed loops of the DF-2. The peak loop lies in the aiming plane and has a
 * sense antenna: a broad peak to the front, nothing to the rear. The null loop faces forward: silent exactly ahead and
 * behind, which shows the direction far more sharply. Both only feel the direction on the map, not how high it is.
 * Waves thrown back by buildings add to the direct one with their own direction and phase, so close to walls the peak
 * moves and the null gets shallow, a little different with every step.
 *
 * Arguments:
 * 0: Position of the transmitter ASL <ARRAY>
 * 1: Position of the loops ASL <ARRAY>
 * 2: Direction of the boom <ARRAY>
 * 3: Null loop (true) or peak loop (false) <BOOL>
 * 4: Wavelength (m) <NUMBER>
 * 5: Reflections from fnc_reflections <ARRAY> (default: [])
 *
 * Return Value:
 * Power compared with a rod antenna at the same place, 1 for the same <NUMBER>
 *
 * Example:
 * [getPosASL beacon, eyePos player, [0, 1, 0], false, 1.23] call tre_sys_beacon_fnc_loopSignal
 *
 * Public: No
 */

params ["_source", "_loops", "_boom", "_null", "_wavelength", ["_reflections", []]];
private _forward = vectorNormalized [_boom select 0, _boom select 1, 0];
// To the right of the boom
private _right = [_forward select 1, -(_forward select 0), 0];
private _gain = if (_null) then {
    { vectorNormalized [_this select 0, _this select 1, 0] vectorDotProduct _right }
} else {
    { (1 + (vectorNormalized [_this select 0, _this select 1, 0] vectorDotProduct _forward)) / 2 }
};

private _real = (_source vectorDiff _loops) call _gain;
private _imaginary = 0;
private _direct = _source distance _loops;
{
    _x params ["_wall", "_part"];
    private _detour = (_source distance _wall) + (_wall distance _loops) - _direct;
    // Half a turn is added by the wall itself
    private _phase = 180 + 360 * ((_detour / _wavelength) mod 1);
    private _field = _part * ((_wall vectorDiff _loops) call _gain);
    _real = _real + _field * cos _phase;
    _imaginary = _imaginary + _field * sin _phase;
} forEach _reflections;

// No real pair of loops is perfect
_real * _real + _imaginary * _imaginary + LOOP_LEAK
