#include "script_component.hpp"
/*
 * Author: TRE
 * Returns the other radios a radio can talk to: those sharing one of its radio modes (tre_arsenalStats_modes) with
 * a frequency band that overlaps its own. Only radios that can be picked in an arsenal (scope 2) are listed; with
 * includes false, it returns the radios it can NOT talk to instead. Sorted by name, cached.
 *
 * Arguments:
 * 0: Radio class name or its config <STRING, CONFIG>
 * 1: Compatible radios (true) or the others (false) <BOOL> (default: true)
 *
 * Return Value:
 * Display names <ARRAY of STRINGs>, empty if the radio has no modes or band in its stats
 *
 * Example:
 * ["ACRE_PRC152"] call tre_arsenal_fnc_getCompatibleRadios
 *
 * Public: No
 */

params [["_item", "", ["", configNull]], ["_includes", true, [true]]];

private _stats = [_item] call FUNC(getRadioStats);
if (count _stats == 0) exitWith {[]};

private _cacheKey = [_stats get "displayName", _includes];
private _cached = GVAR(compatibleRadios) get _cacheKey;
if (!isNil "_cached") exitWith {_cached};

if (isNil QGVAR(arsenalRadios)) then {
    // Every radio that can be picked in an arsenal, once (a full CfgWeapons scan)
    GVAR(arsenalRadios) = ("getNumber (_x >> 'acre_isRadio') == 1 && {getNumber (_x >> 'scope') == 2}" configClasses (configFile >> "CfgWeapons"))
        apply {[_x] call FUNC(getRadioStats)};
};

private _modes = _stats get "modes";
private _low = _stats get "frequencyMin";
private _high = _stats get "frequencyMax";
private _result = [];
if (_modes isNotEqualTo [] && {_low > 0} && {_high > 0}) then {
    {
        private _name = _x get "displayName";
        if (_name != (_stats get "displayName")) then {
            private _talks = (_modes arrayIntersect (_x get "modes")) isNotEqualTo []
                && {(_x get "frequencyMin") <= _high}
                && {(_x get "frequencyMax") >= _low}
                && {(_x get "frequencyMax") > 0};
            if (_talks isEqualTo _includes) then {
                _result pushBackUnique _name;
            };
        };
    } forEach GVAR(arsenalRadios);
    _result sort true;
};

GVAR(compatibleRadios) set [_cacheKey, _result];
_result
