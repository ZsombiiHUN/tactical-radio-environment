#include "script_component.hpp"
/*
 * Author: TRE
 * Volume of radio audio heard on the headset (not a loudspeaker), turned down while the player's headset is lowered.
 * Every headset sound of a radio goes through this: voice, receiver noise (jamming), key-up and end sounds.
 *
 * Arguments:
 * 0: Volume with the headset raised <NUMBER>
 *
 * Return Value:
 * Volume to play <NUMBER>
 *
 * Example:
 * [0.8] call tre_sys_core_fnc_headsetVolume
 *
 * Public: No
 */

params [["_volume", 1, [0]]];

if (GVAR(lowered)) then {
    _volume = _volume * LOWERED_HEADSET_VOLUME * GVAR(globalVolume);
} else {
    _volume = _volume * (if (GVAR(ignoreEarplugs)) then {missionNamespace getVariable [QGVAR(headsetGain), GVAR(globalVolume)]} else {GVAR(globalVolume)});
};

_volume
