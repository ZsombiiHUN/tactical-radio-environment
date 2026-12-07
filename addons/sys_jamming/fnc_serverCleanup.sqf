#include "script_component.hpp"
/*
 * Author: TRE
 * Server, every CLEANUP_INTERVAL s: forgets global jammers whose object was deleted. A destroyed jammer stays (it
 * is off while dead, see fnc_getActiveJammers), so a mission can still remove it by ID.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * None
 *
 * Example:
 * [] call tre_sys_jamming_fnc_serverCleanup
 *
 * Public: No
 */

private _gone = (keys GVAR(globalJammers)) select {isNull ((GVAR(globalJammers) get _x) select JAMMER_OBJECT)};
if (_gone isEqualTo []) exitWith {};
{
    GVAR(globalJammers) deleteAt _x;
} forEach _gone;
publicVariable QGVAR(globalJammers);
GVAR(version) = GVAR(version) + 1;
TRACE_1("jammers of deleted objects removed",_gone);
