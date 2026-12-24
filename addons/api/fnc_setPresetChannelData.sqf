#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Sets the full data set to be utilized for the specified preset name. You should use the return value from getPresetChannelData to provide new data to this function. Improper data will most likely break TRE on all clients.
 * The channel number must be a valid channel for that type of radio. Unlike in the preset channel field functions, it starts at 0.
 * This function must be called on all clients and the server to work properly.
 *
 * Arguments:
 * 0: Radio base type <STRING>
 * 1: Preset name <STRING>
 * 2: Channel number, the first channel is 0 <NUMBER>
 * 3: Channel data <HASH>
 *
 * Return Value:
 * Successful <BOOL>
 *
 * Example:
 * _success = ["ACRE_PRC152", "new_preset", 4, _channelData] call tre_api_fnc_setPresetChannelData;
 *
 * Public: Yes
 */

params [
    ["_radioClass", "", [""]],
    ["_presetName", "", [""]],
    ["_channelNumber", -1, [0]],
    ["_channelData", nil]
];

if (isNil "_channelData" || {!IS_HASH(_channelData)}) exitWith {
    ERROR_2("Channel data for preset %1 of %2 is not a hash.",_presetName,_radioClass);
    false
};

private _presetData = [_radioClass, _presetName] call EFUNC(sys_data,getPresetData);
if (isNil "_presetData") exitWith {false};

private _channels = HASH_GET(_presetData,"channels");
if (_channelNumber < 0 || {_channelNumber >= count _channels}) exitWith {
    WARNING_3("Attempted to set preset data of a non-existent radio channel %1 for %2 (0 to %3)!",_channelNumber,_radioClass,(count _channels)-1);
    false
};

// A copy, so that later changes by the caller do not reach the preset
_channels set [_channelNumber, HASH_COPY(_channelData)];

true
