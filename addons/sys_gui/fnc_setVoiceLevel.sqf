#include "script_component.hpp"
/*
 * Author: TRE
 * Sets the direct speech voice level shared by the Tab volume control and the Ctrl+Tab cycle key.
 * The level is clamped to 0..1 and snapped to the five named steps (whisper, quiet, normal, loud, shout).
 * While transmitting on a radio the applied voice curve stays one step lower, as on key-down.
 *
 * Arguments:
 * 0: Volume Level (0..1) <NUMBER>
 *
 * Return Value:
 * Snapped Volume Level <NUMBER>
 *
 * Example:
 * [0.75] call tre_sys_gui_fnc_setVoiceLevel
 *
 * Public: No
 */

params ["_volumeLevel"];

_volumeLevel = VOLUME_LEVEL_CHANGE * round ((0 max _volumeLevel min 1) / VOLUME_LEVEL_CHANGE);
GVAR(volumeLevel) = _volumeLevel;

if (ACRE_LOCAL_BROADCASTING && {isNil "ACRE_CustomVolumeControl"}) then {
    [_volumeLevel - VOLUME_LEVEL_CHANGE] call FUNC(setVoiceCurveLevel);
} else {
    [_volumeLevel] call FUNC(setVoiceCurveLevel);
};

_volumeLevel
