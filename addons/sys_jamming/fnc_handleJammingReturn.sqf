#include "script_component.hpp"
/*
 * Author: TRE
 * Result of one process_jamming call (fnc_getJamming): adds the jammer's level to the round; when the last result of
 * the round arrives, the power sum of all jammers becomes the radio's jamming level.
 *
 * Arguments:
 * 0: [Receiving radio ID, round] <ARRAY>
 * 1: [Call ID, level (dBm)] <ARRAY>
 *
 * Return Value:
 * None
 *
 * Example:
 * [["ACRE_PRC152_ID_1", 3], ["tre_jammer_2_1_ACRE_PRC152_ID_1", -72.5]] call tre_sys_jamming_fnc_handleJammingReturn
 *
 * Public: No
 */

params ["_args", "_result"];
_args params ["_radioId", "_round"];

private _cache = GVAR(jamCache) get _radioId;
// The radio's cache was dropped or a newer round started: this result is out of date
if (isNil "_cache" || {(_cache select 7) != _round}) exitWith {};

if (_result isNotEqualTo []) then {
    private _level = _result select 1;
    if (_level > JAM_NONE) then {
        _cache set [6, (_cache select 6) + 10 ^ (_level / 10)];
    };
};

private _running = (_cache select 5) - 1;
_cache set [5, _running];
if (_running <= 0) then {
    private _sum = _cache select 6;
    _cache set [1, [JAM_NONE, 10 * log _sum] select (_sum > 0)];
    TRACE_2("jamming round complete",_radioId,_cache select 1);
};
