#include "script_component.hpp"
/*
 * Author: TRE
 * Measures how enclosed the listener is, for the room sound of the 3D headphone audio: one ray straight up
 * (roof) and 8 rays around (walls). Cached: measured again at most every 0.5 seconds.
 *
 * What counts:
 * - Inside a vehicle, the seat's sound attenuation (CfgSoundEffects acreAttenuation, the same value the cabin
 *   sound uses) says how closed the cabin is. A closed cabin is a small room. Open and partly open seats, and
 *   turned out players, also hear the world outside: that is measured with the own vehicle left out of the rays.
 * - On foot the rays start at standing height, so the ground around a prone or crouching player is not a wall.
 * - Terrain is a wall only where it is cliff-steep (cliffs, ravine sides), not on ordinary slopes.
 * - Trees, bushes, power lines and people are not walls or roofs: the rays look past them.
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
// Surfaces looked at along one ray, to see past plants and people
#define RAY_HITS 6
// On foot the rays start at least this high above the feet
#define EAR_HEIGHT 1.5
// Terrain steeper than about 45 degrees reflects like a wall
#define CLIFF_NORMAL_Z 0.7
// Seat attenuation of a fully closed cabin (cars and MRAPs 0.5, tanks, helicopters and planes 0.6)
#define CLOSED_ATTENUATION 0.5
// Typical distance to the cabin walls in metres
#define CABIN_SIZE_LAND 2.5
#define CABIN_SIZE_AIR 4

params ["_position"];

if (diag_tickTime < GVAR(surroundingsNextUpdate)) exitWith {GVAR(surroundings)};
GVAR(surroundingsNextUpdate) = diag_tickTime + 0.5;

private _ignore = acre_player;
private _ignoreVehicle = objNull;
private _cabin = 0; // 0 out in the open .. 1 inside a closed vehicle cabin
private _cabinSize = CABIN_SIZE_LAND;

if (ACRE_IS_SPECTATOR) then {
    _ignore = objNull;
    // First person view of a vehicle: the camera sits inside it
    if (cameraView == "INTERNAL" && {!(cameraOn isKindOf "CAManBase")}) then {
        _ignoreVehicle = cameraOn;
    };
} else {
    private _vehicle = vehicle acre_player;
    if (_vehicle isNotEqualTo acre_player) then {
        _ignoreVehicle = _vehicle;
        if (!isTurnedOut acre_player) then {
            _cabin = (([acre_player] call EFUNC(sys_attenuate,getVehicleAttenuation)) / CLOSED_ATTENUATION) min 1;
        };
        if (_vehicle isKindOf "Air" || {_vehicle isKindOf "Ship"}) then {
            _cabinSize = CABIN_SIZE_AIR;
        };
    } else {
        private _feet = getPosASL acre_player;
        if ((_position select 2) < (_feet select 2) + EAR_HEIGHT) then {
            _position = [_position select 0, _position select 1, (_feet select 2) + EAR_HEIGHT];
        };
    };
};

if (_cabin >= 1) exitWith {
    GVAR(surroundings) = [1, _cabinSize];
    GVAR(surroundings)
};

private _passThrough = nearestTerrainObjects [_position, ["TREE", "SMALL TREE", "BUSH", "POWER LINES"], RAY_AROUND + 10, false, true];

// The first surface along a line that reflects sound, or [] when there is none
private _fnc_firstWall = {
    params ["_from", "_to"];
    private _wall = [];
    {
        _x params ["_hitPosition", "_normal", "_object", "_parent"];
        if (isNull _object) exitWith { // Terrain: nothing behind it is reached
            if ((_normal select 2) < CLIFF_NORMAL_Z) then {
                _wall = _hitPosition;
            };
        };
        if !(
            _object in _passThrough || {_parent in _passThrough}
            || {_object isKindOf "CAManBase"} || {_parent isKindOf "CAManBase"}
        ) exitWith {
            _wall = _hitPosition;
        };
    } forEach (lineIntersectsSurfaces [_from, _to, _ignore, _ignoreVehicle, true, RAY_HITS, "GEOM", "FIRE"]);
    _wall
};

private _roof = ([_position, _position vectorAdd [0, 0, RAY_UP]] call _fnc_firstWall) isNotEqualTo [];

private _hits = 0;
private _distanceSum = 0;
for "_i" from 0 to (RAY_COUNT - 1) do {
    private _angle = _i * 360 / RAY_COUNT;
    private _wall = [_position, _position vectorAdd [RAY_AROUND * sin _angle, RAY_AROUND * cos _angle, 0]] call _fnc_firstWall;
    if (_wall isEqualTo []) then {
        _distanceSum = _distanceSum + RAY_AROUND;
    } else {
        _hits = _hits + 1;
        _distanceSum = _distanceSum + (_position vectorDistance _wall);
    };
};

private _enclosure = 0.6 * ([0, 1] select _roof) + 0.4 * _hits / RAY_COUNT;
private _size = 2 * _distanceSum / RAY_COUNT;

// A partly open cabin (open helicopter, ramp or door gunner seat) is in between the cabin and the outside
GVAR(surroundings) = [_cabin + (1 - _cabin) * _enclosure, _cabin * _cabinSize + (1 - _cabin) * _size];
GVAR(surroundings)
