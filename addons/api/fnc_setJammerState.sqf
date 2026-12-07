#include "script_component.hpp"
/*
 * Author: TRE
 * Switches a radio jammer added with tre_api_fnc_addJammer on or off.
 *
 * Arguments:
 * 0: Jammer ID <STRING>
 * 1: On <BOOL>
 *
 * Return Value:
 * Done (false: no such jammer) <BOOL>
 *
 * Example:
 * [_jammerId, false] call tre_api_fnc_setJammerState
 *
 * Public: Yes
 */

_this call EFUNC(sys_jamming,setJammerState)
