#include "script_component.hpp"
/*
 * Author: TRE
 * Switches a radio jammer added with tre_api_fnc_addJammer on or off. On a client, true for a global jammer means the
 * change was sent to the server, which allows it only for the client that added the jammer, a logged-in admin or a
 * Zeus.
 *
 * Arguments:
 * 0: Jammer ID <STRING>
 * 1: On <BOOL>
 *
 * Return Value:
 * Done or change requested (false: no such jammer) <BOOL>
 *
 * Example:
 * [_jammerId, false] call tre_api_fnc_setJammerState
 *
 * Public: Yes
 */

_this call EFUNC(sys_jamming,setJammerState)
