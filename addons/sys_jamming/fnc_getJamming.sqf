#include "script_component.hpp"
/*
 * Author: TRE
 * Jamming a receiving radio picks up on a frequency: every active jammer whose band covers it, within the cut-off
 * distance, whose sides do not include the listener's, through the same propagation model as radio signals (so
 * distance, terrain, buildings and trees count). Computed in the extension (process_jamming), one call per jammer;
 * the result is cached per radio and, for multi-channel radios, per frequency (JAM_CACHE_TIME s, JAM_CACHE_MOVE m).
 * Return the previous level while computing a new one (fnc_getJammingAt). The holder determines the listener's side.
 *
 * Arguments:
 * 0: Receiving radio ID <STRING>
 * 1: Frequency (MHz) <NUMBER>
 *
 * Return Value:
 * Jamming level inside the receiver's channel (dBm, JAM_NONE for none) <NUMBER>
 *
 * Example:
 * ["ACRE_PRC152_ID_1", 45.5] call tre_sys_jamming_fnc_getJamming
 *
 * Public: No
 */

params ["_radioId", "_f"];

if (!GVAR(enabled)) exitWith { JAM_NONE };

// Both the voice and idle-noise paths use this key, including asynchronous propagation replies.
private _key = _radioId;
if (([_radioId] call EFUNC(sys_radio,receiverCount)) > 1) then {
    _key = format ["%1_f%2", _radioId, _f toFixed 6];
};

if (([] call FUNC(getActiveJammers)) isEqualTo []) exitWith {
    GVAR(jamCache) deleteAt _key;
    JAM_NONE
};

// Fresh enough and the radio's holder has not moved far: no need to look for the antenna (this runs for every signal
// update)
private _cache = GVAR(jamCache) getOrDefault [_key, []];
if (_cache isNotEqualTo [] && {(_cache select 0) == _f} && {(_cache select 4) == GVAR(version)} && {diag_tickTime - (_cache select 2) <= JAM_CACHE_TIME / 2}
    && {!isNull (_cache select 8)} && {((getPosASL (_cache select 8)) distance (_cache select 9)) <= JAM_CACHE_MOVE}) exitWith {
    _cache select 1
};

private _antennas = [_radioId] call EFUNC(sys_components,findAntenna);
if (_antennas isEqualTo []) exitWith { JAM_NONE };

private _antenna = _antennas select 0;
[_key, _f, _antenna, [_antenna select 1] call FUNC(listenerSide)] call FUNC(getJammingAt)
