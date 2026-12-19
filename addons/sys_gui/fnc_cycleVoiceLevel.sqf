#include "script_component.hpp"
/*
 * Author: TRE
 * Handles the cycle voice level key: steps to the next of the five voice levels
 * (normal, loud, shout, whisper, quiet, normal) and briefly shows the volume control.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * Handled <BOOL>
 *
 * Example:
 * [] call tre_sys_gui_fnc_cycleVoiceLevel
 *
 * Public: No
 */

if (!alive acre_player || ACRE_IS_SPECTATOR || GVAR(volumeOpen) || dialog) exitWith {false};

private _step = round (GVAR(volumeLevel) / VOLUME_LEVEL_CHANGE) + 1;
private _volumeLevel = [(_step mod VOLUME_LEVEL_STEPS) * VOLUME_LEVEL_CHANGE] call FUNC(setVoiceLevel);

[_volumeLevel, VOLUME_CONTROL_FLASH_TIME] call FUNC(showVoiceLevel);

true
