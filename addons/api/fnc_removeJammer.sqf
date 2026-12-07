#include "script_component.hpp"
/*
 * Author: TRE
 * Removes a radio jammer added with tre_api_fnc_addJammer (a global one from every machine).
 *
 * Arguments:
 * 0: Jammer ID <STRING>
 *
 * Return Value:
 * Removed (false: no such jammer) <BOOL>
 *
 * Example:
 * [_jammerId] call tre_api_fnc_removeJammer
 *
 * Public: Yes
 */

_this call EFUNC(sys_jamming,removeJammer)
