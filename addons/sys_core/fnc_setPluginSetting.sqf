#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Handles setting TeamSpeak plugin settings. They are also kept for when the pipe opens (fnc_restorePluginState).
 *
 * Arguments:
 * 0: Setting Name <STRING>
 * 1: Setting Value <STRING>
 *
 * Return Value:
 * None
 *
 * Example:
 * ["globalVolume", "1.5"] call tre_sys_core_fnc_setPluginSetting
 *
 * Public: No
 */

// Can only be connected in multiplayer or in debug mode
#ifndef DEBUG_MODE_FULL
if (!isMultiplayer) exitWith {};
#endif
if (!hasInterface) exitWith {};

params ["_name", "_value"];

GVAR(pluginSettings) set [_name, _value];

if (EGVAR(sys_io,serverStarted)) then {
    ["setSetting", [_name, _value]] call EFUNC(sys_rpc,callRemoteProcedure);
};
