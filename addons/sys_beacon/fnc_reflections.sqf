#include "script_component.hpp"
/*
 * Author: TRE
 * Walls near the receiver that throw a signal back: the larger buildings within REFLECTION_RANGE, the strongest few. With
 * something solid in the direct way they count double.
 *
 * Arguments:
 * 0: Position of the transmitter ASL <ARRAY>
 * 1: Position of the receiver ASL <ARRAY>
 * 2: Buildings from fnc_walls <ARRAY>
 *
 * Return Value:
 * [[position ASL, strength compared with the direct wave], ...] <ARRAY>
 *
 * Example:
 * [getPosASL beacon, eyePos player, [eyePos player] call tre_sys_beacon_fnc_walls] call tre_sys_beacon_fnc_reflections
 *
 * Public: No
 */

params ["_source", "_receiver", "_walls"];
if (_walls isEqualTo []) exitWith {[]};
private _way = _source vectorDiff _receiver;
private _end = _receiver vectorAdd ((vectorNormalized _way) vectorMultiply ((vectorMagnitude _way) min REFLECTION_RANGE));
private _factor = [1, 2] select (lineIntersects [_receiver, _end, player]);
_walls apply {[_x select 0, _factor * (_x select 1)]}
