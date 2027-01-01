#include "script_component.hpp"
/*
 * Author: Brett Mayson
 * Set if the player speaks through their unit or the remote controlled unit.
 *
 * Arguments:
 * 0: Speak through player (true) or remote controlled unit (false) <BOOL>
 *
 * Return Value:
 * None
 *
 * Example:
 * [true] call tre_sys_zeus_fnc_setUsePlayer
 *
 * Public: No
 */

params ["_usePlayer"];

private _isTalking = ACRE_LOCAL_SPEAKING;

[] call EFUNC(sys_core,localStopSpeaking);

acre_player = if (_usePlayer) then { player } else { acre_current_player };
// Save the last used value for the remote controlled unit, read again when it is controlled the next time
acre_current_player setVariable [QGVAR(usePlayer), _usePlayer];

if (_isTalking) then {
    [] call EFUNC(sys_core,localStartSpeaking);
};
