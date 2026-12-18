#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Sets the audio source on the provided radio ID.
 * Possible Values for ACRE_PRC148: ["INTAUDIO", "TOPAUDIO", "TOPSIDETON", "SIDEAUDIO", "SIDESIDETON"]
 * Possible Values for ACRE_PRC152: ["INTAUDIO", "TOPAUDIO"]
 * Possible Values for ACRE_SEM52SL: ["INTSPEAKER", "HEADSET"]
 * Possible Values for ACRE_SEM70: ["INTSPEAKER", "HEADSET"]
 * Possible Values for ACRE_PRC163: ["INTAUDIO", "TOPAUDIO"]
 * (a radio's values are its CfgWeapons tre_audioPaths[])
 *
 * Arguments:
 * 0: Radio ID <STRING>
 * 1: Audio Source <STRING>
 *
 * Return Value:
 * Success <BOOL>
 *
 * Example:
 * _success = ["ACRE_PRC148_ID_123", "INTAUDIO"] call tre_api_fnc_setRadioAudioSource
 *
 * Public: Yes
 */

params [
    ["_radioId", "", [""]],
    ["_audioSource", "", [""]]
];

private _radioType = [_radioId] call FUNC(getBaseRadio);
// Audio sources of the radio: CfgWeapons tre_audioPaths[]
private _audioSources = getArray (configFile >> "CfgWeapons" >> _radioType >> "tre_audioPaths");
if !(_audioSource in _audioSources) exitWith {false};

[_radioId, "setState", ["audioPath", _audioSource]] call EFUNC(sys_data,dataEvent);

true
