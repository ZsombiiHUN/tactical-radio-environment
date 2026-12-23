#include "script_component.hpp"
/*
 * Author: TRE
 * Jamming level at one receiving antenna (see fnc_getJamming): starts a new computation when the cached one is out of
 * date, and returns the last completed level meanwhile.
 *
 * Arguments:
 * 0: Cache key, the receiving radio ID <STRING>
 * 1: Frequency (MHz) <NUMBER>
 * 2: Antenna: [name, object, position ASL, direction, up direction] as sys_components' findAntenna returns them <ARRAY>
 * 3: Side of the listener <SIDE>
 *
 * Return Value:
 * Jamming level inside the receiver's channel (dBm, JAM_NONE for none) <NUMBER>
 *
 * Example:
 * ["ACRE_PRC152_ID_1", 45.5, _antenna, west] call tre_sys_jamming_fnc_getJammingAt
 *
 * Public: No
 */

params ["_radioId", "_f", "_antenna", "_listenerSide"];
_antenna params ["_antennaName", "_antennaObject", "_antennaPos", "_antennaDir", ["_antennaUp", [0, 0, 0]]];

private _jammers = [] call FUNC(getActiveJammers);

private _cache = GVAR(jamCache) get _radioId;
if (isNil "_cache") then {
    // frequency, level, time, position, version, running, sum (mW), round, antenna object, its position
    _cache = [-1, JAM_NONE, -1e9, _antennaPos, -1, 0, 0, -1, objNull, [0, 0, 0]];
    GVAR(jamCache) set [_radioId, _cache];
};
_cache params ["_cachedF", "_level", "_time", "_cachedPos", "_version", "_running"];

private _stale = _cachedF != _f || {_version != GVAR(version)} || {diag_tickTime - _time > JAM_CACHE_TIME} || {(_cachedPos distance _antennaPos) > JAM_CACHE_MOVE};
// A round still running is waited for, unless its results got lost
if (!_stale || {_running > 0 && {diag_tickTime - _time < 5 * JAM_CACHE_TIME}}) exitWith { _level };

private _cutoff = GVAR(cutoff);

GVAR(jamRound) = GVAR(jamRound) + 1;
private _round = GVAR(jamRound);
_cache set [0, _f];
_cache set [2, diag_tickTime];
_cache set [3, _antennaPos];
_cache set [4, GVAR(version)];
_cache set [6, 0];
_cache set [7, _round];
_cache set [8, _antennaObject];
_cache set [9, getPosASL _antennaObject];
// One for this function until every jammer is sent, so results that arrive in between cannot finish the round early
_cache set [5, 1];

{
    _x params ["_id", "_entry", "_sides"];
    _entry params ["_object", "_power", "_band", "", "", "_height"];
    _band params ["_low", "_high"];

    if (_f + CHANNEL_BANDWIDTH / 2 >= _low && {_f - CHANNEL_BANDWIDTH / 2 <= _high} && {GVAR(affectOwnSide) || {!(_listenerSide in _sides)}}) then {
        private _jammerPos = [_object, _height] call FUNC(jammerAntennaPosition);
        // Straight distance, as the extension measures it (it also fades the jammer out before the cut-off)
        if ((_jammerPos distance _antennaPos) <= _cutoff) then {
            private _rxEnvironment = [_antennaObject, _antennaPos, _jammerPos] call EFUNC(sys_signal,getAntennaEnvironment);
            private _jammerEnvironment = [_object, _jammerPos, _antennaPos] call EFUNC(sys_signal,getAntennaEnvironment);
            _cache set [5, (_cache select 5) + 1];
            [
                "process_jamming",
                [
                    format ["%1_%2", _id, _radioId],
                    _jammerPos,
                    _antennaPos,
                    _antennaDir,
                    _antennaName,
                    _f,
                    _power * 1000 * GVAR(strength),
                    _low,
                    _high,
                    _cutoff,
                    EGVAR(sys_signal,terrainScaling),
                    ACRE_SIGNAL_DEBUGGING,
                    EGVAR(sys_signal,omnidirectionalRadios)
                ] + _jammerEnvironment + _rxEnvironment + [_antennaUp],
                2,
                FUNC(handleJammingReturn),
                [_radioId, _round]
            ] call EFUNC(sys_core,callExt);
        };
    };
} forEach _jammers;

// All sent: count this function's share as done (completes the round at once when no jammer applies)
[[_radioId, _round], []] call FUNC(handleJammingReturn);

_cache select 1
