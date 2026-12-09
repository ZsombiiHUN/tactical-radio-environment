#include "script_component.hpp"
/*
 * Author: TRE
 * Text of one of a radio's arsenal stats, for the ACE Arsenal's stats and the Virtual Arsenal's tooltips. Empty when
 * the radio has no data for the stat (the ACE Arsenal then hides it).
 *
 * Arguments:
 * 0: Stat, one of the STAT_* IDs in script_component.hpp <NUMBER>
 * 1: Radio class name or its config <STRING, CONFIG>
 * 2: Short form, for one line in the ACE Arsenal (lists at most 3 radios) <BOOL> (default: true)
 *
 * Return Value:
 * Stat text <STRING>
 *
 * Example:
 * [0, "ACRE_PRC152"] call tre_arsenal_fnc_statText
 *
 * Public: No
 */

#define MAX_LISTED_RADIOS 3

params [["_stat", -1, [0]], ["_item", "", ["", configNull]], ["_short", true, [true]]];

private _stats = [_item] call FUNC(getRadioStats);
if (count _stats == 0) exitWith {""};

// "1 - 20 W" when both ends share a unit, else "800 mW - 2 W"
private _fnc_span = {
    params ["_low", "_high"];
    _low params ["_lowNumber", "_lowUnit"];
    _high params ["_highNumber", "_highUnit"];
    if (_lowNumber == _highNumber && {_lowUnit == _highUnit}) exitWith {format ["%1 %2", _highNumber, _highUnit]};
    if (_lowUnit == _highUnit) exitWith {format ["%1 – %2 %3", _lowNumber, _highNumber, _highUnit]};
    format ["%1 %2 – %3 %4", _lowNumber, _lowUnit, _highNumber, _highUnit]
};

private _fnc_radioList = {
    params ["_names"];
    if (!_short || {count _names <= MAX_LISTED_RADIOS}) exitWith {_names joinString ", "};
    format [LLSTRING(listMore), (_names select [0, MAX_LISTED_RADIOS]) joinString ", ", count _names - MAX_LISTED_RADIOS]
};

private _fnc_compatible = {
    params ["_stats", "_item"];
    if ((_stats get "modes") isEqualTo [] || {(_stats get "frequencyMax") <= 0}) exitWith {""};
    private _compatible = [_item, true] call FUNC(getCompatibleRadios);
    if (_compatible isEqualTo []) exitWith {LLSTRING(compatibleSameOnly)};
    private _others = [_item, false] call FUNC(getCompatibleRadios);
    if (_others isEqualTo []) exitWith {LLSTRING(compatibleAll)};
    // In one line, "all except" the few it cannot talk to reads better than a long list
    if (_short && {count _others < count _compatible}) exitWith {
        format [LLSTRING(compatibleAllExcept), [_others] call _fnc_radioList]
    };
    [_compatible] call _fnc_radioList
};

// Each case leaves its text as the switch's value (no exitWith inside the switch)
switch (_stat) do {
    case STAT_FREQUENCY: {
        private _low = _stats get "frequencyMin";
        private _high = _stats get "frequencyMax";
        if (_low > 0 && {_high > 0}) then {
            [[_low] call FUNC(formatFrequency), [_high] call FUNC(formatFrequency)] call _fnc_span
        } else {""}
    };
    case STAT_POWER: {
        private _power = _stats get "power";
        if (_power > 0) then {
            [[(_stats get "powerMin") max 1] call FUNC(formatPower), [_power] call FUNC(formatPower)] call _fnc_span
        } else {""}
    };
    case STAT_RACK_POWER: {
        private _rackPower = _stats get "rackPower";
        if (_rackPower > 0) then {([_rackPower] call FUNC(formatPower)) joinString " "} else {""}
    };
    case STAT_RANGE_OPEN;
    case STAT_RANGE_TOWN: {
        private _range = _stats get "range";
        if (_range isEqualTo []) then {""} else {
            private _index = [0, 2] select (_stat == STAT_RANGE_TOWN);
            format [LLSTRING(rangeValue), [_range select _index] call FUNC(formatDistance), [_range select (_index + 1)] call FUNC(formatDistance)]
        }
    };
    case STAT_RANGE_LEGACY: {
        // Other mods' radios with the old free-text range and no range[] of their own
        if ((_stats get "range") isEqualTo []) then {_stats get "rangeText"} else {""}
    };
    case STAT_VOICE: {
        switch (_stats get "voice") do {
            case VOICE_ANALOG: {LLSTRING(voiceAnalog)};
            case VOICE_ANALOG_DIGITAL: {LLSTRING(voiceAnalogDigital)};
            case VOICE_DIGITAL: {LLSTRING(voiceDigital)};
            default {""};
        }
    };
    case STAT_COMPATIBLE: {
        [_stats, _item] call _fnc_compatible
    };
    case STAT_EXTERNAL_SPEAKER: {
        if ((_stats get "externalSpeaker") > 0) then {localize "str_lib_info_yes"} else {localize "str_lib_info_no"}
    };
    default {""};
}
