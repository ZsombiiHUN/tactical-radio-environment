#include "script_component.hpp"
/*
 * Author: TRE
 * Refreshes the speaking cache after another machine changed the data of a radio or rack, only as far as the listener
 * can notice the change. Data of every radio in the mission comes in here, most of it from radios the listener cannot
 * hear, and refreshing every radio talker is expensive.
 *
 * Arguments:
 * 0: Unique radio or rack ID <STRING>
 *
 * Return Value:
 * None
 *
 * Example:
 * ["ACRE_PRC152_ID_1"] call tre_sys_core_fnc_radioDataChanged
 *
 * Public: No
 */

params ["_radioId"];

if (!hasInterface || {!GVAR(speaking_cache_valid)}) exitWith {};

// The radio list the cache was made with, a change of the list itself is noticed by fnc_speaking.
// IDs from events and from the inventory can differ in case.
private _playerRadios = GVAR(coreCache) getVariable ["playerRadios", []];
if ((_playerRadios findIf {_x == _radioId}) != -1 || {!([_radioId] call EFUNC(sys_radio,isUniqueRadio))}) exitWith {
    GVAR(speaking_cache_valid) = false; // a radio the listener hears with, or a rack
};

{
    if ((_x getVariable [QGVAR(currentSpeakingRadio), ""]) == _radioId) then {
        _x setVariable [QGVAR(speakingCacheDirty), true]; // the other talkers are unchanged
    };
} forEach GVAR(keyedMicRadios);
