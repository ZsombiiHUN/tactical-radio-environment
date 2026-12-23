#include "script_component.hpp"
/*
 * Author: Killerswin2
 * Handler code for the VOIP channel name.
 *
 * Arguments:
 * 0: VOIP Channel Name from the plugin <STRING>
 *
 * Return Value:
 * Handled <BOOL>
 *
 * Example:
 * ["ACRE"] call tre_sys_core_fnc_handleGetVOIPChannelName
 *
 * Public: No
 */

params [["_codes", "", [""]]];

// Sent as character codes, as a name can contain commas and letters that do not survive the way to the game
GVAR(voipChannelName) = toString ((_codes splitString " ") apply {parseNumber _x});

true
