#include "script_component.hpp"
/*
 * Author: TRE
 * Surroundings of an antenna for the propagation model: the ground under it, the trees or buildings around it,
 * whether it is inside a building or a closed vehicle, and how noisy the radio environment is.
 * Cached for a few seconds per antenna and place.
 *
 * Arguments:
 * 0: Object the antenna belongs to (unit, vehicle, ground spike antenna, weapon holder) <OBJECT>
 * 1: Antenna position ASL <ARRAY>
 * 2: Other antenna position ASL, omit for a local survey <ARRAY> (default: [])
 *
 * Return Value:
 * [ground ASL (m), ground cover (CLUTTER_*), cover height (m), woodland depth (m), indoors (0/1),
 *  vehicle loss (dB), noise environment (NOISE_*)] <ARRAY>
 *
 * Example:
 * [player, getPosASL player, getPosASL cursorObject] call tre_sys_signal_fnc_getAntennaEnvironment
 *
 * Public: No
 */

params ["_object", "_posASL", ["_otherASL", []]];

// Several receivers can share the same antenna in the same frame. Only the
// local properties belong in its cache. Never write a path into the shared array.
private _forPath = {
    if ((_this select 1) != CLUTTER_TREES) exitWith { _this };
    private _result = +_this;
    // Older survey scripts have no bearing. Preserve their radial estimate.
    if (_otherASL isEqualTo []) exitWith {
        _result set [3, WOODLAND_RADIUS];
        {
            private _count = count (nearestTerrainObjects [_posASL, ["TREE", "SMALL TREE"], _x, false, true]);
            if (_count < WOODLAND_TREES * (_x / WOODLAND_RADIUS) ^ 2 * 0.6) exitWith {};
            _result set [3, _x];
        } forEach [60, 120, WOODLAND_MAX_DEPTH];
        _result
    };
    _result set [3, [_posASL, _otherASL] call FUNC(getWoodlandDepth)];
    _result
};

_posASL params ["_posX", "_posY", "_posZ"];

// Cached on the object, per place (an object can have several antennas). The vehicle the object is in and whether it is
// turned out are compared as they are, so getting in or out or turning out takes effect at once.
private _parent = objectParent _object;
private _turnedOut = isTurnedOut _object;
private _key = format ["%1|%2|%3", round (_posX / ENVIRONMENT_CACHE_GRID), round (_posY / ENVIRONMENT_CACHE_GRID), round _posZ];
private _cache = _object getVariable QGVAR(environmentCache);
if (isNil "_cache") then {
    _cache = createHashMap;
    _object setVariable [QGVAR(environmentCache), _cache];
};
private _cached = _cache getOrDefault [_key, []];
if (_cached isNotEqualTo [] && {(_cached select 0) > diag_tickTime} && {(_cached select 1) isEqualTo _parent} && {(_cached select 2) isEqualTo _turnedOut}) exitWith {
    (_cached select 3) call _forPath
};
if (count _cache > ENVIRONMENT_CACHE_MAX) then {
    _cache = createHashMap;
    _object setVariable [QGVAR(environmentCache), _cache];
};

private _pos2D = [_posX, _posY];
private _ground = getTerrainHeightASL _pos2D;

// Median of the heights of up to 9 objects
private _medianHeight = {
    params ["_objects", "_minimum", "_default"];
    private _heights = [];
    {
        (boundingBoxReal _x) params ["_corner1", "_corner2"];
        private _height = (_corner2 select 2) - (_corner1 select 2);
        if (_height >= _minimum) then { _heights pushBack _height; };
    } forEach (_objects select [0, 9]);
    if (_heights isEqualTo []) exitWith { _default };
    _heights sort true;
    _heights select floor (count _heights / 2)
};

// Buildings around the antenna (map objects and placed ones)
private _buildings = nearestTerrainObjects [_pos2D, BUILDING_TYPES, BUILDING_RADIUS, false, true];
{
    _buildings pushBackUnique _x;
} forEach (nearestObjects [_pos2D, ["House"], BUILDING_RADIUS, true]);
private _buildingCount = count _buildings;

private _clutter = CLUTTER_OPEN;
private _coverHeight = 0;
if (_buildingCount >= BUILDINGS_SUBURBAN) then {
    _clutter = [CLUTTER_SUBURBAN, CLUTTER_URBAN, CLUTTER_DENSE_URBAN] select ((parseNumber (_buildingCount >= BUILDINGS_URBAN)) + (parseNumber (_buildingCount >= BUILDINGS_DENSE_URBAN)));
    _coverHeight = [_buildings, 2.5, 10] call _medianHeight;
} else {
    // Local woodland classification and canopy height
    private _trees = nearestTerrainObjects [_pos2D, ["TREE", "SMALL TREE"], WOODLAND_RADIUS, false, true];
    if (count _trees >= WOODLAND_TREES) then {
        _clutter = CLUTTER_TREES;
        _coverHeight = [_trees, 3, 15] call _medianHeight;
    };
};

// Radio noise (ITU-R P.372 environmental categories)
private _noise = NOISE_RURAL;
switch (_clutter) do {
    case CLUTTER_DENSE_URBAN;
    case CLUTTER_URBAN: { _noise = NOISE_CITY; };
    case CLUTTER_SUBURBAN: { _noise = NOISE_RESIDENTIAL; };
    default {
        if (count (nearestTerrainObjects [_pos2D, ["HOUSE", "BUILDING", "CHURCH", "CHAPEL"], NOISE_RADIUS, false, true]) < NOISE_RURAL_BUILDINGS) then {
            _noise = NOISE_QUIET_RURAL;
        };
    };
};

private _unit = [objNull, _object] select (_object isKindOf "CAManBase");

// Inside a closed vehicle: a radio carried by someone in the cabin (vehicle antennas are on the outside)
private _vehicleLoss = 0;
if (!isNull _unit && {!isNull objectParent _unit} && {!isTurnedOut _unit}) then {
    private _closed = (([_unit] call EFUNC(sys_attenuate,getVehicleAttenuation)) / CLOSED_CABIN_ATTENUATION) min 1;
    private _effect = [_unit] call EFUNC(sys_attenuate,getAttenuationEffectType);
    _vehicleLoss = _closed * ([VEHICLE_LOSS_CAR, VEHICLE_LOSS_ARMOR] select (_effect in ["TankAttenuation", "MrapAttenuation"]));
};

// Inside a building: a roof above and walls of the same building around
private _indoor = 0;
if (!isNull _unit && {isNull objectParent _unit}) then {
    private _eye = eyePos _unit;
    private _roof = lineIntersectsSurfaces [_eye, _eye vectorAdd [0, 0, 30], _unit, objNull, true, 1, "GEOM", "NONE"];
    if (_roof isEqualTo []) exitWith {};
    (_roof select 0) params ["", "", "_hitObject", "_parent"];
    private _building = [_hitObject, _parent] select (!isNull _parent);
    if !(_building isKindOf "Building" || {_building isKindOf "House"} || {_building in _buildings}) exitWith {};
    private _walls = 0;
    {
        private _hit = lineIntersectsSurfaces [_eye, _eye vectorAdd _x, _unit, objNull, true, 1, "GEOM", "NONE"];
        if (_hit isNotEqualTo [] && {((_hit select 0) select 2) isEqualTo _building || {((_hit select 0) select 3) isEqualTo _building}}) then {
            _walls = _walls + 1;
        };
    } forEach [[15, 0, 0], [-15, 0, 0], [0, 15, 0], [0, -15, 0]];
    if (_walls >= 2) then { _indoor = 1; };
};

private _environment = [_ground, _clutter, _coverHeight, 0, _indoor, _vehicleLoss, _noise];
_cache set [_key, [diag_tickTime + ENVIRONMENT_CACHE_TIME, _parent, _turnedOut, _environment]];
TRACE_3("antenna environment",_object,_posASL,_environment);

_environment call _forPath
