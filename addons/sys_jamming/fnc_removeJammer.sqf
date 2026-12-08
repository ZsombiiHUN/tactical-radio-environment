#include "script_component.hpp"
/*
 * Author: TRE
 * Removes a jammer (see tre_api_fnc_removeJammer). On a client, a global jammer's removal is a request to the server
 * (fnc_serverRequest), which removes it only for the client that added it, an admin or a Zeus.
 *
 * Arguments:
 * 0: Jammer ID <STRING>
 *
 * Return Value:
 * Removed, or on a client: removal of a global jammer requested (false: no such jammer) <BOOL>
 *
 * Example:
 * ["tre_jammer_2_1_123456"] call tre_sys_jamming_fnc_removeJammer
 *
 * Public: No
 */

params [["_id", "", [""]]];

if (_id in GVAR(localJammers)) exitWith {
    GVAR(localJammers) deleteAt _id;
    GVAR(version) = GVAR(version) + 1;
    true
};
if !(_id in GVAR(globalJammers)) exitWith { false };

if (isServer) exitWith {
    ["remove", _id] call FUNC(serverRequest)
};
["remove", _id] remoteExecCall [QFUNC(serverRequest), SERVER_OWNER];
true
