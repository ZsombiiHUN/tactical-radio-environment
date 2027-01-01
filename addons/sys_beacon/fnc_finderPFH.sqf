#include "script_component.hpp"
/*
 * Author: TRE
 * Ten times a second: reading of the DF-2 in the player's hands, its screen and its tone.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * None
 *
 * Example:
 * [] call tre_sys_beacon_fnc_finderPFH
 *
 * Public: No
 */

disableSerialization;
private _held = [] call FUNC(finderHeld);
private _panel = findDisplay PANEL_ID;
if (!isNull _panel && {!(_panel getVariable [QGVAR(tx), false])} && {!_held || {(_panel getVariable [QGVAR(unit), objNull]) != player}}) then {
    _panel closeDisplay 2;
};

private _on = _held && {GVAR(volume) > 0};
if (_on != GVAR(receiverActive)) then {
    GVAR(receiverActive) = _on;
    GVAR(finderLinks) = [];
    GVAR(smoothed) = 0;
    [] call FUNC(resetMarks);
};
// The screen in the hands of others shows what this player's own does, so it has to go dark with it
if (!_on && {!GVAR(screenLit)}) exitWith {
    if (_held) then { [0, false] call FUNC(renderFinder) };
};
GVAR(screenLit) = _on;
if (!_on) exitWith { [0, false] call FUNC(renderFinder) };

private _now = diag_tickTime;
private _loops = eyePos player;

// Trigger: null loop as long as it is held
private _null = GVAR(nullMode) || {inputAction "defaultAction" > 0 && {!dialog} && {!visibleMap}};
if (_null != GVAR(nullNow)) then {
    GVAR(nullNow) = _null;
    [] call FUNC(resetMarks);
    ["Acre_GenericClick", [0, 0, 0], [0, 0, 0], 0.35, false] call EFUNC(sys_sounds,playSound);
};

private _boom = player weaponDirection RECEIVER_WEAPON;
private _wavelength = 300 / GVAR(frequency);
private _beacons = 0;
private _jammers = 0;
{
    _x params ["_source", "_level", "_reflections", "_jammer"];
    private _power = 10 ^ ((_level - GVAR(attenuation)) / 10) * ([_source, _loops, _boom, _null, _wavelength, _reflections] call FUNC(loopSignal));
    if (_jammer) then { _jammers = _jammers + _power } else { _beacons = _beacons + _power };
} forEach GVAR(finderLinks);

// The receiver's own noise keeps the reading moving
private _level = 10 * log (_beacons + _jammers + 10 ^ (DF_MIN / 10)) + (random 0.5) - 0.25;
private _reading = linearConversion [DF_MIN - 0.5, DF_MAX, _level, 0, 999, true];
GVAR(smoothed) = GVAR(smoothed) + 0.5 * (_reading - GVAR(smoothed));
_reading = round GVAR(smoothed);

if (_reading >= (GVAR(maximum) select 0) || {_now > (GVAR(maximum) select 1)}) then { GVAR(maximum) = [_reading, _now + MARK_TIME] };
if (_reading <= (GVAR(minimum) select 0) || {_now > (GVAR(minimum) select 1)}) then { GVAR(minimum) = [_reading, _now + MARK_TIME] };
[_reading, true] call FUNC(renderFinder);

// The beacon's tone gets lost in the noise of a stronger jammer
private _strength = _reading / 999;
if (_strength > 0.03 && {_beacons > _jammers} && {_now >= GVAR(nextPulse)}) then {
    playSoundUI ["TRE_BeaconPulse", ([0, 0.07, 0.15, 0.3] select GVAR(volume)) * (0.2 + 0.8 * _strength)];
    GVAR(nextPulse) = _now + 1.3 - 0.95 * _strength;
};
