#include "script_component.hpp"
/*
 * Author: TRE
 * Estimate effective woodland depth from one antenna towards its peer, for an antenna
 * in a forest or in the open facing one. Sample overlapping disks along the horizontal
 * path. A single clearing contributes no loss but does not end a stand. Two empty disks
 * end it, so from the open only a forest starting within about 40 m counts. The
 * extension stops counting where the path rises above the canopy, and scales
 * overlapping endpoint depths to the link length before applying P.833.
 *
 * Arguments:
 * 0: Antenna position ASL <ARRAY>
 * 1: Other antenna position ASL <ARRAY>
 *
 * Return Value:
 * [effective wooded distance (m), canopy height of those trees (m, 0 without trees)] <ARRAY>
 *
 * Example:
 * [[14400,22000,80], [14700,22000,80]] call tre_sys_signal_fnc_getWoodlandDepth
 *
 * Public: No
 */

params ["_from", "_to"];

private _distance = _from distance2D _to;
if (_distance < 0.01) exitWith { [0, 0] };

// A stationary pair can resample several times per second. Retain the
// horizontal endpoints in order: opposite ends need independent estimates.
if (isNil QGVAR(woodlandPaths) || {count GVAR(woodlandPaths) >= WOODLAND_CACHE_MAX}) then {
    GVAR(woodlandPaths) = createHashMap;
};
private _pathKey = str [_from select 0, _from select 1, _to select 0, _to select 1];
private _path = GVAR(woodlandPaths) getOrDefault [_pathKey, []];
if (_path isNotEqualTo [] && {(_path select 0) > diag_tickTime}) exitWith { _path select 1 };
private _expires = diag_tickTime + ENVIRONMENT_CACHE_TIME;

private _limit = _distance min WOODLAND_MAX_DEPTH;
private _dx = ((_to select 0) - (_from select 0)) / _distance;
private _dy = ((_to select 1) - (_from select 1)) / _distance;

// Cache counts by sample position, never a depth by antenna alone. Keep the
// grid finer than the antenna cache so moving past an edge changes the path.
if (isNil QGVAR(woodlandSamples) || {count GVAR(woodlandSamples) >= WOODLAND_CACHE_MAX}) then {
    GVAR(woodlandSamples) = createHashMap;
};

private _depth = 0;
private _heightSum = 0;
private _gap = false;
for "_start" from 0 to _limit step WOODLAND_STEP do {
    private _length = WOODLAND_STEP min (_limit - _start);
    if (_length <= 0) exitWith {};
    private _mid = _start + 0.5 * _length;
    private _pos = [
        round ((_from select 0) + _dx * _mid),
        round ((_from select 1) + _dy * _mid)
    ];
    private _key = str _pos;
    private _sample = GVAR(woodlandSamples) getOrDefault [_key, []];
    if (_sample isEqualTo [] || {(_sample select 0) <= diag_tickTime}) then {
        private _objects = nearestTerrainObjects [_pos, ["TREE", "SMALL TREE"], WOODLAND_SAMPLE_RADIUS, false, true];
        // Canopy: median height of up to five trees, as fnc_getAntennaEnvironment measures it
        // (shorter than 3 m ignored, WOODLAND_DEFAULT_HEIGHT when none is taller)
        private _heights = [];
        {
            (boundingBoxReal _x) params ["_corner1", "_corner2"];
            private _treeHeight = (_corner2 select 2) - (_corner1 select 2);
            if (_treeHeight >= 3) then { _heights pushBack _treeHeight; };
        } forEach (_objects select [0, 5]);
        _heights sort true;
        private _height = if (_heights isEqualTo []) then { WOODLAND_DEFAULT_HEIGHT } else { _heights select floor (count _heights / 2) };
        _sample = [diag_tickTime + ENVIRONMENT_CACHE_TIME, count _objects, _height];
        GVAR(woodlandSamples) set [_key, _sample];
    };

    _expires = _expires min (_sample select 0);
    private _trees = _sample select 1;
    if (_gap && {_trees == 0}) exitWith {};
    _gap = _trees == 0;
    private _wooded = _length * (1 min (_trees / WOODLAND_FULL_COUNT));
    _depth = _depth + _wooded;
    _heightSum = _heightSum + _wooded * (_sample param [2, WOODLAND_DEFAULT_HEIGHT]);
};

private _result = [_depth, if (_depth > 0) then { _heightSum / _depth } else { 0 }];
GVAR(woodlandPaths) set [_pathKey, [_expires, _result]];
_result
