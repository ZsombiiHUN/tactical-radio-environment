#include "..\script_component.hpp"
/*
 * Author: TRE contributors
 * Return to HOME and discard any pending input.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * None
 *
 * Example:
 * [] call tre_sys_prc163_fnc_resetPanel
 *
 * Public: No
 */

GVAR(page) = 0;
GVAR(menu) = "";
GVAR(cursor) = 0;
GVAR(entry) = "";
GVAR(message) = "";
GVAR(error) = "";
GVAR(field) = "";
GVAR(preset) = 0;
GVAR(choice) = 0;
GVAR(lastTap) = -1;
GVAR(unlock) = false;
nil
