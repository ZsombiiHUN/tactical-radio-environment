#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Sets the full data set to be utilized for the specified preset name. Improper data will most likely break TRE on all clients. This function must be called on all clients and the server to work properly.
 * The data is copied. A preset that does not exist yet is created, an existing one is replaced.
 *
 * Arguments:
 * 0: Radio base type <STRING>
 * 1: Preset name <STRING>
 * 2: Preset data <HASH>
 *
 * Return Value:
 * Successful <BOOL>
 *
 * Example:
 * _presetData = ["ACRE_PRC152", "default"] call tre_api_fnc_getPresetData;
 * _success = ["ACRE_PRC152", "new_preset", _presetData] call tre_api_fnc_setPresetData;
 *
 * Public: Yes
 */

params [
    ["_radioClass", "", [""]],
    ["_presetName", "", [""]],
    ["_presetData", locationNull, [locationNull]]
];

if (_radioClass isEqualTo "" || {_presetName isEqualTo ""} || {!IS_HASH(_presetData)}) exitWith {false};

// Every radio registers its default presets, so a class without any is not a radio
if (!HASH_HASKEY(EGVAR(sys_data,radioPresets),_radioClass)) exitWith {
    WARNING_1("Attempted to set preset data for unknown radio class %1!",_radioClass);
    false
};

[_radioClass, _presetName, HASH_COPY(_presetData)] call EFUNC(sys_data,registerRadioPreset);

true
