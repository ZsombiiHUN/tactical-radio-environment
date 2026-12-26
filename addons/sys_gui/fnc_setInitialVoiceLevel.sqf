#include "script_component.hpp"
/*
 * Author: TRE
 * Sets the direct speech voice level the player starts the mission with, from the settings. Group leaders can have a
 * level of their own.
 * Based on an idea by 3Mydlo3 (ArmaForces) that ACRE2 has as well.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * Volume Level <NUMBER>
 *
 * Example:
 * [] call tre_sys_gui_fnc_setInitialVoiceLevel
 *
 * Public: No
 */

private _level = GVAR(initialVoiceLevel);
if (GVAR(initialVoiceLevelLeader) != VOICE_LEVEL_SAME && {acre_player isEqualTo leader acre_player}) then {
    _level = GVAR(initialVoiceLevelLeader);
};
TRACE_1("initial voice level",_level);

[_level] call FUNC(setVoiceLevel)
