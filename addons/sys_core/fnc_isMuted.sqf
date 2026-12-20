#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * This function determines is used to check if the unit should be muted on TeamSpeak or not.
 * A unit is muted when it is dead, or when it is unconscious (vanilla revive, ACE Medical,
 * KAT Advanced Medical) and the "Unconscious players cannot speak" setting is on. A Zeus talking
 * from the curator camera is not muted by their own unconscious body. Not while another mod controls
 * unconscious voice (see fnc_isUnconsciousVoiceManaged).
 *
 * Arguments:
 * 0: unit <OBJECT>
 *
 * Return Value:
 * should the unit be muted <BOOL>
 *
 * Example:
 * [acre_player] call tre_sys_core_fnc_isMuted
 *
 * Public: No
 */

params ["_player"];

// if (_player in GVAR(muting)) exitWith {
    // true
// };

private _ret = false;

if (!isNull _player) then {
    private _alive = [_player] call FUNC(getAlive);
    if (_alive != 1) then {
        _ret = true;
    } else {
        // Unconscious units cannot talk, directly or on the radio. lifeState covers vanilla revive and
        // ACE/KAM (both use setUnconscious); ACE_isUnconscious covers the moment before lifeState updates.
        // Spectators are never muted by this: their unit may still be lying unconscious. Neither is a Zeus
        // while talking from the camera: that voice comes from the camera, not from the body.
        // A mod that controls unconscious voice through ACE's acre_sys_core_isDisabled* variables ([UM] ACE Medical
        // Additions) decides on its own; processDirectSpeaker and canUnitTransmit honour those variables.
        if (GVAR(unconsciousMute) && {
            !([] call FUNC(isUnconsciousVoiceManaged))
        } && {
            !([ACRE_IS_SPECTATOR, (_player getVariable [QGVAR(ts3id), -1]) in ACRE_SPECTATORS_LIST] select (_player isNotEqualTo acre_player))
        } && {
            !(_player getVariable [QEGVAR(sys_zeus,inZeus), false])
        } && {
            lifeState _player isEqualTo "INCAPACITATED" || {_player getVariable ["ACE_isUnconscious", false]}
        }) then {
            _ret = true;
        };
    };
};

_ret
