#include "script_component.hpp"
/*
 * Author: TRE
 * Checks if a unit wears a packed antenna mast and is able to set it up.
 *
 * Arguments:
 * 0: Unit <OBJECT>
 *
 * Return Value:
 * Can set up a mast <BOOL>
 *
 * Example:
 * [acre_player] call tre_sys_gsa_fnc_canDeployMast
 *
 * Public: No
 */

params ["_unit"];

alive _unit
&& {isNull objectParent _unit}
&& {([_unit] call FUNC(getPackedMast)) != ""}
&& {lifeState _unit != "INCAPACITATED"}
&& {!(_unit getVariable ["ACE_isUnconscious", false])}
&& {!surfaceIsWater getPosWorld _unit || {(getPosASLW _unit) select 2 > 0.5}}
