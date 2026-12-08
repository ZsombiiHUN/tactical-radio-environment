#include "script_component.hpp"
/*
 * Author: TRE
 * Removes a radio jammer added with tre_api_fnc_addJammer (a global one from every machine). On a client, true for a
 * global jammer means the removal was sent to the server, which removes it only for the client that added it, a
 * logged-in admin or a Zeus.
 *
 * Arguments:
 * 0: Jammer ID <STRING>
 *
 * Return Value:
 * Removed or removal requested (false: no such jammer) <BOOL>
 *
 * Example:
 * [_jammerId] call tre_api_fnc_removeJammer
 *
 * Public: Yes
 */

_this call EFUNC(sys_jamming,removeJammer)
