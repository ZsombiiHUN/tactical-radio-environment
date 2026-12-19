#include "script_component.hpp"
/*
 * Author: mharis001
 * Handles using the scroll wheel to change the volume level while the volume control key is held.
 * The level is applied when the key is released.
 *
 * Arguments:
 * 0: Display (not used) <DISPLAY>
 * 1: Scroll Amount <NUMBER>
 *
 * Return Value:
 * None
 *
 * Example:
 * [DISPLAY, 1.2] call tre_sys_gui_fnc_onMouseZChanged
 *
 * Public: No
 */

params ["", "_scroll"];

if (!GVAR(volumeOpen) || {_scroll == 0}) exitWith {};

GVAR(volumeLevel) = 0 max (GVAR(volumeLevel) + VOLUME_LEVEL_CHANGE * (_scroll / abs _scroll)) min 1;
[GVAR(volumeLevel), -1] call FUNC(showVoiceLevel);
