#include "script_component.hpp"
/*
 * Author: TRE
 * Background noise level (dBA) at a unit that might hear the talker: quiet day/night base, wind, rain,
 * a running engine of the unit's own vehicle or of the talker's vehicle, and recent shots and explosions.
 *
 * Arguments:
 * 0: Listening unit <OBJECT>
 * 1: Talker <OBJECT>
 *
 * Return Value:
 * Noise level (dBA) <NUMBER>
 *
 * Example:
 * [cursorObject, player] call tre_sys_core_fnc_aiHearingNoise
 *
 * Public: No
 */

params [["_unit", objNull, [objNull]], ["_talker", objNull, [objNull]]];

private _now = time;
private _ear = eyePos _unit;

private _power = 10 ^ (([AI_HEARING_DAY_NOISE, AI_HEARING_NIGHT_NOISE] select (sunOrMoon < 0.5)) / 10);

// Wind in the ears and the vegetation: ~34 dBA at 2 m/s, ~43 at 5 m/s, ~51 at 10 m/s
private _windSpeed = vectorMagnitude wind;
if (_windSpeed > 0.5) then {
    _power = _power + 10 ^ ((20 + 30 * log (1 + _windSpeed)) / 10);
};

// Rain: ~45 dBA light ... ~60 dBA heavy
if (rain > 0.05) then {
    _power = _power + 10 ^ ((45 + 15 * rain) / 10);
};

private _vehUnit = vehicle _unit;
if (_vehUnit isNotEqualTo _unit && {isEngineOn _vehUnit}) then {
    _power = _power + 10 ^ (AI_HEARING_ENGINE_INSIDE / 10);
};

private _vehTalker = vehicle _talker;
if (_vehTalker isNotEqualTo _talker && {_vehTalker isNotEqualTo _vehUnit} && {isEngineOn _vehTalker}) then {
    private _distance = ((getPosASL _vehTalker) vectorDistance _ear) max 1;
    _power = _power + 10 ^ ((AI_HEARING_ENGINE_OUTSIDE - 20 * log _distance) / 10);
};

{
    _x params ["_eventPos", "_eventTime", "_level", "_hold"];
    if (_now - _eventTime <= _hold) then {
        private _distance = (_eventPos vectorDistance _ear) max 1;
        private _atEar = _level - 20 * log _distance - ((AI_HEARING_EXCESS_PER_M * _distance) min AI_HEARING_EXCESS_MAX);
        _power = _power + 10 ^ (_atEar / 10);
    };
} forEach GVAR(aiHearingEvents);

10 * log _power
