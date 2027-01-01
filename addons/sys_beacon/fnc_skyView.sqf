#include "script_component.hpp"
/*
 * Author: TRE
 * Can the beacon see the sky? Not under a roof, a bridge or water. The vehicle of its carrier does not count.
 *
 * Arguments:
 * 0: Beacon or its carrier <OBJECT>
 *
 * Return Value:
 * View of the sky <BOOL>
 *
 * Example:
 * [player] call tre_sys_beacon_fnc_skyView
 *
 * Public: No
 */

params ["_source"];
private _from = if (_source isKindOf "CAManBase") then { eyePos _source } else { (getPosASL _source) vectorAdd [0, 0, 0.3] };
if (surfaceIsWater _from && {(_from select 2) < 0}) exitWith { false };
lineIntersectsSurfaces [_from, _from vectorAdd [0, 0, 100], _source, objectParent _source, true, 1, "GEOM", "NONE"] isEqualTo []
