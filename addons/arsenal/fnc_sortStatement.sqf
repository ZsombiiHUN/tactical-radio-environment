#include "script_component.hpp"
/*
 * Author: TRE
 * Sort value of an item for the ACE Arsenal's radio sorts. Items that are not radios get 0.
 *
 * Arguments:
 * 0: Stat to sort by: STAT_FREQUENCY (lowest frequency), STAT_POWER (highest power) or STAT_RANGE_OPEN (longest
 *    range on open ground) <NUMBER>
 * 1: Item config <CONFIG>
 *
 * Return Value:
 * Sort value <NUMBER>
 *
 * Example:
 * [3, configFile >> "CfgWeapons" >> "ACRE_PRC152"] call tre_arsenal_fnc_sortStatement
 *
 * Public: No
 */

params [["_stat", -1, [0]], ["_config", configNull, [configNull]]];

private _stats = [_config] call FUNC(getRadioStats);
if (count _stats == 0) exitWith {0};

switch (_stat) do {
    case STAT_FREQUENCY: {_stats get "frequencyMin"};
    case STAT_POWER: {_stats get "power"};
    case STAT_RANGE_OPEN: {
        private _range = _stats get "range";
        if (_range isEqualTo []) then {0} else {_range select 1}
    };
    default {0};
};
