#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Returns true or false whether the provided radio ID has audio source set to speaker or not. Radios with a
 * loudspeaker name its audio source in CfgWeapons tre_speakerAudioPath.
 *
 * Arguments:
 * 0: Radio ID <STRING>
 *
 * Return Value:
 * Is Audio Source Speaker <BOOL>
 *
 * Example:
 * _isSpeaker = ["ACRE_PRC148_ID_123"] call tre_api_fnc_isRadioSpeaker
 *
 * Public: Yes
 */

params [
    ["_radioId", "", [""]]
];

private _radioType = [_radioId] call FUNC(getBaseRadio);
private _speakerPath = getText (configFile >> "CfgWeapons" >> _radioType >> "tre_speakerAudioPath");

_speakerPath != "" && {([_radioId] call FUNC(getRadioAudioSource)) == _speakerPath}
