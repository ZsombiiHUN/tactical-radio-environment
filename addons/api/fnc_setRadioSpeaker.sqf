#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Sets the audio source to speaker or back to default on the provided radio ID.
 *
 * Arguments:
 * 0: Radio ID <STRING>
 * 1: Speaker <BOOL>
 *
 * Return Value:
 * Success <BOOL>
 *
 * Example:
 * _success = ["ACRE_PRC148_ID_123", true] call tre_api_fnc_setRadioSpeaker
 * _success = ["ACRE_PRC148_ID_123", false] call tre_api_fnc_setRadioSpeaker
 *
 * Public: Yes
 */

params [
    ["_radioId", "", [""]],
    ["_speaker", true, [true]]
];

private _radioType = [_radioId] call FUNC(getBaseRadio);
private _config = configFile >> "CfgWeapons" >> _radioType;
// Radios with a loudspeaker name their speaker and headset audio sources in CfgWeapons
private _audioSource = getText (_config >> (["tre_headsetAudioPath", "tre_speakerAudioPath"] select _speaker));
if (_audioSource == "") exitWith {false};

[_radioId, "setState", ["audioPath", _audioSource]] call EFUNC(sys_data,dataEvent);

true
