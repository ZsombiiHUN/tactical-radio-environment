#include "script_component.hpp"
/*
 * Author: TRE
 * Measures how enclosed the listener is, for the room sound of the 3D headphone audio: one ray straight up
 * (roof) and 8 rays around at head height (walls). Cached: measured again at most every 0.5 seconds.
 *
 * Arguments:
 * 0: Listener position (ASL) <ARRAY>
 *
 * Return Value:
 * 0: Enclosure, 0 open field .. 1 closed room <NUMBER>
 * 1: Typical distance to the surrounding walls in metres <NUMBER>
 *
 * Example:
 * [getPosASL player] call tre_sys_core_fnc_getSurroundings
 *
 * Public: No
 */

#define RAY_UP 25
#define RAY_AROUND 30
#define RAY_COUNT 8

params ["_position"];

if (diag_tickTime < GVAR(surroundingsNextUpdate)) exitWith {GVAR(surroundings)};
GVAR(surroundingsNextUpdate) = diag_tickTime + 0.5;

private _ignore = [acre_player, objNull] select ACRE_IS_SPECTATOR;
private _roof = (lineIntersectsSurfaces [_position, _position vectorAdd [0, 0, RAY_UP], _ignore, objNull, true, 1, "GEOM", "FIRE"]) isNotEqualTo [];

private _hits = 0;
private _distanceSum = 0;
for "_i" from 0 to (RAY_COUNT - 1) do {
    private _angle = _i * 360 / RAY_COUNT;
    private _end = _position vectorAdd [RAY_AROUND * sin _angle, RAY_AROUND * cos _angle, 0];
    private _intersections = lineIntersectsSurfaces [_position, _end, _ignore, objNull, true, 1, "GEOM", "FIRE"];
    if (_intersections isEqualTo []) then {
        _distanceSum = _distanceSum + RAY_AROUND;
    } else {
        _hits = _hits + 1;
        _distanceSum = _distanceSum + (_position vectorDistance ((_intersections select 0) select 0));
    };
};

private _enclosure = 0.6 * ([0, 1] select _roof) + 0.4 * _hits / RAY_COUNT;
private _size = 2 * _distanceSum / RAY_COUNT;
GVAR(surroundings) = [_enclosure, _size];
GVAR(surroundings)
