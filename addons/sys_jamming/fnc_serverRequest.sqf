#include "script_component.hpp"
/*
 * Author: TRE
 * Server: a client's request to change the global jammers (remoteExecCall, the only way clients change them), checked by
 * fnc_changeJammers. The server's own changes go there directly: inside a server function that a client started with
 * remoteExec, remoteExecutedOwner still names that client.
 *
 * Arguments:
 * 0: Request: "add", "state" or "remove" <STRING>
 * 1: Jammer ID <STRING>
 * 2: "add": jammer entry (fnc_addJammer); "state": on <ARRAY, BOOL>
 *
 * Return Value:
 * Done <BOOL>
 *
 * Example:
 * ["remove", "tre_jammer_3_1_123456"] remoteExecCall ["tre_sys_jamming_fnc_serverRequest", 2]
 *
 * Public: No
 */

params [["_request", "", [""]], ["_id", "", [""]], ["_value", []]];

[[SERVER_OWNER, remoteExecutedOwner] select isRemoteExecuted, _request, _id, _value] call FUNC(changeJammers)
