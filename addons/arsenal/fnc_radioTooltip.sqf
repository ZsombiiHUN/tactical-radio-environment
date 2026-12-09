#include "script_component.hpp"
/*
 * Author: TRE
 * Tooltip with a radio's stats, for the Virtual Arsenal's item lists. Empty for items that are not radios. Cached.
 *
 * Arguments:
 * 0: Item class name <STRING>
 *
 * Return Value:
 * Tooltip, one stat per line <STRING>
 *
 * Example:
 * ["ACRE_PRC152"] call tre_arsenal_fnc_radioTooltip
 *
 * Public: No
 */

params [["_class", "", [""]]];

private _key = toLower _class;
private _tooltip = GVAR(radioTooltips) get _key;
if (!isNil "_tooltip") exitWith {_tooltip};

_tooltip = "";
private _stats = [_class] call FUNC(getRadioStats);
if (count _stats > 0) then {
    private _lines = [_stats get "displayName"];
    {
        _x params ["_stat", "_label"];
        private _text = [_stat, _class, false] call FUNC(statText);
        if (_text != "") then {
            _lines pushBack format ["%1: %2", _label, _text];
        };
    } forEach [
        [STAT_FREQUENCY, LLSTRING(frequencyRange)],
        [STAT_POWER, LLSTRING(transmitPower)],
        [STAT_RACK_POWER, LLSTRING(rackPower)],
        [STAT_RANGE_OPEN, LLSTRING(rangeOpen)],
        [STAT_RANGE_TOWN, LLSTRING(rangeTown)],
        [STAT_RANGE_LEGACY, LLSTRING(effectiveRange)],
        [STAT_VOICE, LLSTRING(voice)],
        [STAT_COMPATIBLE, LLSTRING(compatible)],
        [STAT_EXTERNAL_SPEAKER, LLSTRING(externalSpeaker)]
    ];
    if ((_stats get "range") isNotEqualTo []) then {
        _lines pushBack LLSTRING(rangeNote);
    };
    _tooltip = _lines joinString endl;
};

GVAR(radioTooltips) set [_key, _tooltip];
_tooltip
