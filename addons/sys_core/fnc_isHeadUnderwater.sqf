#include "script_component.hpp"
/*
 * Author: TRE
 * Checks whether a unit's head is under the water surface. Measured against the wave surface at the unit, not
 * sea level 0: waves move the surface by about +-0.25 m and a player swimming on the surface has their eyes only
 * a few cm above it. The 0.2 m margin keeps surface swimmers out.
 *
 * Arguments:
 * 0: Unit <OBJECT>
 *
 * Return Value:
 * Head is underwater <BOOL>
 *
 * Example:
 * [acre_player] call tre_sys_core_fnc_isHeadUnderwater
 *
 * Public: No
 */

params ["_unit"];

if (isNull _unit) exitWith { false };

private _eyePos = eyePos _unit;
if (!surfaceIsWater _eyePos) exitWith { false };

// getPosASLW is relative to the wave surface, so the difference is the water level at the unit
private _waterLevel = ((getPosASL _unit) select 2) - ((getPosASLW _unit) select 2);

(_eyePos select 2) - _waterLevel < -0.2
