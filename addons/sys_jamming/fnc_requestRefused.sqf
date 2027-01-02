#include "script_component.hpp"
/*
 * Author: TRE
 * Client: the server refused one of this machine's requests to add, switch or remove a global jammer
 * (fnc_changeJammers). Logged here too, since fnc_addJammer has already returned the jammer ID. The Zeus module waits for
 * this answer (fnc_zeusAddJammer).
 *
 * Arguments:
 * 0: Request: "add", "state" or "remove" <STRING>
 * 1: Jammer ID <STRING>
 * 2: Reason <STRING>
 *
 * Return Value:
 * None
 *
 * Example:
 * ["add", "tre_jammer_3_1_123456", "owns 32 jammers already"] call tre_sys_jamming_fnc_requestRefused
 *
 * Public: No
 */

params [["_request", "", [""]], ["_id", "", [""]], ["_reason", "", [""]]];

if (isRemoteExecuted && {remoteExecutedOwner != SERVER_OWNER}) exitWith {};

WARNING_3("the server refused jammer request %1 %2: %3",_request,_id,_reason);

if (_request == "add" && {_id in GVAR(zeusRequests)}) then {
    GVAR(zeusRequests) set [_id, true];
};
