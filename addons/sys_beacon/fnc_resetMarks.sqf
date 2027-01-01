#include "script_component.hpp"
/*
 * Author: TRE
 * Forgets the highest and the lowest reading of the DF-2.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * None
 *
 * Example:
 * [] call tre_sys_beacon_fnc_resetMarks
 *
 * Public: No
 */

GVAR(maximum) = [0, -1];
GVAR(minimum) = [0, -1];
