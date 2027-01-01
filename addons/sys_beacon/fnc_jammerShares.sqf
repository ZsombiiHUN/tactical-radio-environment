#include "script_component.hpp"
/*
 * Author: TRE
 * The DF-2 hears jammers from their own direction. Splits the jamming level at the receiver among the jammers on its
 * frequency by power and distance.
 *
 * Arguments:
 * 0: Jamming level at the receiver (dBm) <NUMBER>
 * 1: Frequency (MHz) <NUMBER>
 * 2: Position of the receiver ASL <ARRAY>
 *
 * Return Value:
 * [[position ASL, level (dBm)], ...] <ARRAY>
 *
 * Example:
 * [-80, 243, eyePos player] call tre_sys_beacon_fnc_jammerShares
 *
 * Public: No
 */

params ["_level", "_frequency", "_receiver"];
private _side = side group player;
private _shares = [];
private _sum = 0;
{
    _x params ["", "_entry", "_sides"];
    _entry params ["_object", "_power", "_band", "", "", "_height"];
    _band params ["_low", "_high"];
    if (_frequency >= _low && {_frequency <= _high} && {EGVAR(sys_jamming,affectOwnSide) || {!(_side in _sides)}}) then {
        private _position = [_object, _height] call EFUNC(sys_jamming,jammerAntennaPosition);
        private _share = _power / (1 max (_position distanceSqr _receiver));
        _sum = _sum + _share;
        _shares pushBack [_position, _share];
    };
} forEach ([] call EFUNC(sys_jamming,getActiveJammers));
_shares select {(_x select 1) > 0} apply {[_x select 0, _level + 10 * log ((_x select 1) / _sum)]}
