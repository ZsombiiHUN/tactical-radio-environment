#include "script_component.hpp"
/*
 * Author: TRE
 * Sound loss (dB) on the path between two points: spreading, outdoor excess loss, terrain and walls.
 * Every surface counts (a building wall is entered and left, inner walls add more). Trees, bushes and people
 * are looked past. Vehicle cabins are not included (fnc_aiHearingCabinLoss).
 *
 * Arguments:
 * 0: From position ASL <ARRAY>
 * 1: To position ASL <ARRAY>
 * 2: Object to ignore <OBJECT> (default: objNull)
 * 3: Second object to ignore <OBJECT> (default: objNull)
 *
 * Return Value:
 * Loss (dB) <NUMBER>
 *
 * Example:
 * [eyePos player, eyePos cursorObject, vehicle player, vehicle cursorObject] call tre_sys_core_fnc_aiHearingPathLoss
 *
 * Public: No
 */

params ["_from", "_to", ["_ignore1", objNull, [objNull]], ["_ignore2", objNull, [objNull]]];

private _distance = (_from vectorDistance _to) max 1;
private _loss = 20 * log _distance + ((AI_HEARING_EXCESS_PER_M * _distance) min AI_HEARING_EXCESS_MAX);

if (terrainIntersectASL [_from, _to]) then {
    // A path that only grazes bumps in the ground loses a little; one that goes through a hill loses a lot
    private _lift = [0, 0, AI_HEARING_TERRAIN_CLEARANCE];
    if (terrainIntersectASL [_from vectorAdd _lift, _to vectorAdd _lift]) then {
        _loss = _loss + AI_HEARING_TERRAIN_LOSS;
    } else {
        _loss = _loss + AI_HEARING_TERRAIN_GRAZING_LOSS;
    };
};

private _walls = 0;
{
    _x params ["", "", "_object"];
    // objNull = terrain (handled above)
    if (!isNull _object && {!(_object isKindOf "CAManBase")} && {!([_object] call FUNC(aiHearingIsFoliage))}) then {
        _walls = _walls + 1;
    };
} forEach (lineIntersectsSurfaces [_from, _to, _ignore1, _ignore2, true, AI_HEARING_RAY_HITS, "GEOM", "FIRE", false]);

_loss + ((_walls * AI_HEARING_WALL_LOSS) min AI_HEARING_WALLS_MAX)
