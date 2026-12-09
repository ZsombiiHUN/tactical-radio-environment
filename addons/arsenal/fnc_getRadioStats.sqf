#include "script_component.hpp"
/*
 * Author: TRE
 * Returns a radio's arsenal stats from its CfgWeapons config (tre_arsenalStats_*), cached per class. Items that are not
 * radios get an empty hash map. Unique radios (ACRE_PRC152_ID_1) inherit their base class's stats.
 *
 * Keys: "displayName", "frequencyMin", "frequencyMax" (Hz, 0 = unknown), "powerMin", "power", "rackPower"
 * (mW, 0 = unknown or none), "range" (m: open clear, open max, town clear, town max; [] = unknown), "rangeText" (old
 * free-text effectiveRange of other mods' radios), "voice" (-1 = unknown), "modes" (CfgAcreRadioModes classes),
 * "externalSpeaker" (0/1).
 *
 * Arguments:
 * 0: Radio class name or its config <STRING, CONFIG>
 *
 * Return Value:
 * Stats <HASHMAP>
 *
 * Example:
 * ["ACRE_PRC152"] call tre_arsenal_fnc_getRadioStats
 *
 * Public: No
 */

params [["_item", "", ["", configNull]]];

private _config = if (_item isEqualType "") then {
    if (_item == "") then {configNull} else {configFile >> "CfgWeapons" >> _item}
} else {
    _item
};

private _key = toLower configName _config;
private _stats = GVAR(radioStats) get _key;
if (!isNil "_stats") exitWith {_stats};

_stats = createHashMap;
if (isClass _config && {getNumber (_config >> "acre_isRadio") == 1}) then {
    private _power = getNumber (_config >> QEGVAR(arsenalStats,transmitPower));
    private _powerMin = _power;
    if (isNumber (_config >> QEGVAR(arsenalStats,transmitPowerMin))) then {
        _powerMin = getNumber (_config >> QEGVAR(arsenalStats,transmitPowerMin)) min _power;
    };

    private _range = getArray (_config >> QEGVAR(arsenalStats,range));
    if (count _range != 4 || {!(_range isEqualTypeAll 0)}) then {
        _range = [];
    };

    private _voice = -1;
    if (isNumber (_config >> QEGVAR(arsenalStats,voice))) then {
        _voice = getNumber (_config >> QEGVAR(arsenalStats,voice));
    };

    _stats set ["displayName", getText (_config >> "displayName")];
    _stats set ["frequencyMin", getNumber (_config >> QEGVAR(arsenalStats,frequencyMin))];
    _stats set ["frequencyMax", getNumber (_config >> QEGVAR(arsenalStats,frequencyMax))];
    _stats set ["powerMin", _powerMin];
    _stats set ["power", _power];
    _stats set ["rackPower", getNumber (_config >> QEGVAR(arsenalStats,rackPower))];
    _stats set ["range", _range];
    _stats set ["rangeText", getText (_config >> QEGVAR(arsenalStats,effectiveRange))];
    _stats set ["voice", _voice];
    _stats set ["modes", getArray (_config >> QEGVAR(arsenalStats,modes)) select {_x isEqualType ""}];
    _stats set ["externalSpeaker", parseNumber (getNumber (_config >> QEGVAR(arsenalStats,externalSpeaker)) > 0)];
};

GVAR(radioStats) set [_key, _stats];
_stats
