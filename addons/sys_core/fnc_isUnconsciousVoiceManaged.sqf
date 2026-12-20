#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Checks whether another mod controls the voice of unconscious players through ACE's ACRE mute variables
 * (acre_sys_core_isDisabled / acre_sys_core_isDisabledRadio). TRE then leaves unconscious voice to that mod:
 * its own unconscious mute stands aside, and those variables also mute spectators.
 *
 * Supported:
 * - [UM] ACE Medical Additions (Workshop 3759398218), "Voice while unconscious" (UM_unconVoice_mode) not "Off".
 *   The mod writes both variables on every downed player once a second and hands them back to ACE on waking.
 *   The setting is global, so every machine gives the same answer.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * Voice of unconscious players is managed by another mod <BOOL>
 *
 * Example:
 * [] call tre_sys_core_fnc_isUnconsciousVoiceManaged
 *
 * Public: No
 */

(missionNamespace getVariable ["UM_unconVoice_mode", 0]) isNotEqualTo 0
