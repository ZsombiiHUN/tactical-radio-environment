#include "script_component.hpp"
/*
 * Author: Killerswin2
 * Handler code for the VOIP server name.
 *
 * Arguments:
 * 0: VOIP Server Name from the plugin <STRING>
 *
 * Return Value:
 * Handled <BOOL>
 *
 * Example:
 * ["Best TRE Server"] call tre_sys_core_fnc_handleGetVOIPServerName
 *
 * Public: No
 */

params [["_codes", "", [""]]];

// Sent as character codes, as a name can contain commas and letters that do not survive the way to the game
GVAR(voipServerName) = toString ((_codes splitString " ") apply {parseNumber _x});

true
