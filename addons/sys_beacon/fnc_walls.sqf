#include "script_component.hpp"
/*
 * Author: TRE
 * Buildings near the receiver that are large enough to throw a signal back.
 *
 * Arguments:
 * 0: Position of the receiver ASL <ARRAY>
 *
 * Return Value:
 * [[position ASL, strength 0 to 0.55], ...], the strongest first <ARRAY>
 *
 * Example:
 * [eyePos player] call tre_sys_beacon_fnc_walls
 *
 * Public: No
 */

params ["_receiver"];
private _walls = [];
{
    (0 boundingBoxReal _x) params ["_min", "_max"];
    private _size = _max vectorDiff _min;
    private _width = (_size select 0) max (_size select 1);
    private _height = _size select 2;
    if (_width >= 4 && {_height >= 2.5}) then {
        private _position = getPosASL _x;
        _position set [2, _receiver select 2];
        private _across = sqrt (_width * _height);
        private _distance = ((_position distance2D _receiver) - _width / 2) max 1;
        _walls pushBack [0.55 * _across / (_across + _distance), _position];
    };
} forEach (nearestObjects [ASLToAGL _receiver, ["House"], REFLECTION_RANGE, true]);
_walls sort false;
(_walls select [0, REFLECTION_COUNT]) apply {[_x select 1, _x select 0]}
