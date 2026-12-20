#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Checks whether a unit should be muted on TeamSpeak. Dead units are muted. For unconscious
 * units, UM's voice flag takes precedence over TRE's unconscious mute setting when enabled.
 * Only UM can mute unconscious spectators. Zeus camera speech is exempt.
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
if (isNull _player) exitWith {false};
if (([_player] call FUNC(getAlive)) != 1) exitWith {true};

private _aceDown = _player getVariable ["ACE_isUnconscious", false];
if (!_aceDown && {lifeState _player != "INCAPACITATED"}) exitWith {false};
if (_player getVariable [QEGVAR(sys_zeus,inZeus), false]) exitWith {false};

// Apply UM's full mute at the source, even if a spectator listener has no unit mapping yet.
// This also tells aliveMonitor to release held radio and intercom keys.
if (_aceDown && {[] call FUNC(isUnconsciousVoiceManaged)}) exitWith {
    _player getVariable ["acre_sys_core_isDisabled", false]
};

if (!GVAR(unconsciousMute)) exitWith {false};
if (_player isEqualTo acre_player) exitWith {!ACRE_IS_SPECTATOR};
!((_player getVariable [QGVAR(ts3id), -1]) in ACRE_SPECTATORS_LIST)
