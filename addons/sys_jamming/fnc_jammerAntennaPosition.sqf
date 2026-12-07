#include "script_component.hpp"
/*
 * Author: TRE
 * Position of a jammer's antenna: above the top of its object (a tower's top, a vehicle's roof, a carrier's head).
 *
 * Arguments:
 * 0: Jammer object <OBJECT>
 * 1: Antenna height above the top of the object (m), below 0 for JAMMER_ANTENNA_ABOVE_TOP <NUMBER>
 *
 * Return Value:
 * Antenna position ASL <ARRAY>
 *
 * Example:
 * [tower1, -1] call tre_sys_jamming_fnc_jammerAntennaPosition
 *
 * Public: No
 */

params ["_object", "_height"];

if (_height < 0) then {
    _height = JAMMER_ANTENNA_ABOVE_TOP;
};

private _top = if (_object isKindOf "CAManBase") then {
    // Worn: the head of the carrier (or of the vehicle seat it sits in)
    (eyePos _object) select 2
} else {
    (_object modelToWorldWorld [0, 0, (boundingBoxReal _object) select 1 select 2]) select 2
};

private _pos = getPosASL _object;
_pos set [2, _top + _height];

_pos
