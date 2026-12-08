#include "script_component.hpp"
/*
 * Author: TRE
 * Switches a jammer on or off (see tre_api_fnc_setJammerState). On a client, switching a global jammer is a request
 * to the server (fnc_serverRequest), which allows it only for the client that added it, an admin or a Zeus.
 *
 * Arguments:
 * 0: Jammer ID <STRING>
 * 1: On <BOOL>
 *
 * Return Value:
 * Done, or on a client: switching a global jammer requested (false: no such jammer) <BOOL>
 *
 * Example:
 * ["tre_jammer_2_1_123456", false] call tre_sys_jamming_fnc_setJammerState
 *
 * Public: No
 */

params [["_id", "", [""]], ["_on", true, [true]]];

private _entry = GVAR(localJammers) get _id;
if (!isNil "_entry") exitWith {
    _entry set [JAMMER_ON, _on];
    GVAR(version) = GVAR(version) + 1;
    true
};
if !(_id in GVAR(globalJammers)) exitWith { false };

if (isServer) exitWith {
    ["state", _id, _on] call FUNC(serverRequest)
};
["state", _id, _on] remoteExecCall [QFUNC(serverRequest), SERVER_OWNER];
true
