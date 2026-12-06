#include "script_component.hpp"
/*
 * Author: TRE
 * Returns the TRE radio sound model of a radio (its microphone, voice coding, receiver and speaker in the plugin),
 * from the radio class's tre_soundModel config value. Radios without one (other mods) get the generic sound (0).
 * Cached per radio ID: a radio ID never changes its class.
 *
 * Arguments:
 * 0: Radio ID <STRING>
 *
 * Return Value:
 * Sound model <NUMBER> - 0 generic, 1..15 (see tre::dsp::RadioModel in extensions/src/ACRE2Core/RadioVoice.h)
 *
 * Example:
 * ["ACRE_PRC152_ID_1"] call tre_sys_core_fnc_radioSoundModel
 *
 * Public: No
 */

params [["_radioId", "", [""]]];

if (isNil QGVAR(radioSoundModels)) then {
    GVAR(radioSoundModels) = createHashMap;
};

private _model = GVAR(radioSoundModels) get _radioId;
if (isNil "_model") then {
    _model = round getNumber (configFile >> "CfgWeapons" >> _radioId >> "tre_soundModel");
    if (_model < 0 || {_model > 15}) then {
        _model = 0;
    };
    GVAR(radioSoundModels) set [_radioId, _model];
};

_model
