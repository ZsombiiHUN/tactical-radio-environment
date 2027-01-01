#include "script_component.hpp"
/*
 * Author: TRE contributors
 * Frees an ID that was handed out but is not going to be used, instead of waiting for the garbage collection.
 *
 * Arguments:
 * 0: Unique radio ID <STRING>
 *
 * Return Value:
 * None
 *
 * Example:
 * ["acre_prc152_id_1"] call tre_sys_server_fnc_releaseId
 *
 * Public: No
 */

params ["_radioId"];
_radioId = toLower _radioId;

// Confirmed or released in the meantime: it may belong to somebody else by now
private _index = GVAR(unacknowledgedIds) find _radioId;
if (_index == -1) exitWith {};

GVAR(unacknowledgedIds) deleteAt _index;
GVAR(pendingSetups) deleteAt _radioId;
HASH_REM(GVAR(masterIdTable),_radioId);
[_radioId] call FUNC(collect);
