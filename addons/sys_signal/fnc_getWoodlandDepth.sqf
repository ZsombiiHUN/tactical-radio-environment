#include "script_component.hpp"
/*
 * Author: TRE
 * Estimate effective woodland depth from one wooded antenna towards its peer.
 * Sample overlapping disks along the horizontal path. A single clearing contributes
 * no loss but does not end a stand. Two empty disks end it. The extension scales
 * overlapping endpoint depths to the link length before applying P.833.
 *
 * Arguments:
 * 0: Antenna position ASL <ARRAY>
 * 1: Other antenna position ASL <ARRAY>
 *
 * Return Value:
 * Effective wooded distance in metres <NUMBER>
 *
 * Example:
 * [[14400,22000,80], [14700,22000,80]] call tre_sys_signal_fnc_getWoodlandDepth
 *
 * Public: No
 */

params ["_from", "_to"];

private _distance = _from distance2D _to;
if (_distance < 0.01) exitWith { 0 };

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
        private _count = count (nearestTerrainObjects [_pos, ["TREE", "SMALL TREE"], WOODLAND_SAMPLE_RADIUS, false, true]);
        _sample = [diag_tickTime + ENVIRONMENT_CACHE_TIME, _count];
        GVAR(woodlandSamples) set [_key, _sample];
    };

    _expires = _expires min (_sample select 0);
    private _trees = _sample select 1;
    if (_gap && {_trees == 0}) exitWith {};
    _gap = _trees == 0;
    _depth = _depth + _length * (1 min (_trees / WOODLAND_FULL_COUNT));
};

GVAR(woodlandPaths) set [_pathKey, [_expires, _depth]];
_depth
