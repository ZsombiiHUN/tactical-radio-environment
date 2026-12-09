#include "script_component.hpp"
/*
 * Author: TRE
 * Server: may this machine switch or remove a global jammer? The server may (its scripts and Eden modules), so may the
 * client that added the jammer, a logged-in admin, and a Zeus (the Zeus module switches any object's jammer).
 *
 * Arguments:
 * 0: Owner ID of the asking machine (remoteExecutedOwner) <NUMBER>
 * 1: Jammer ID <STRING>
 *
 * Return Value:
 * Allowed <BOOL>
 *
 * Example:
 * [3, "tre_jammer_3_1_123456"] call tre_sys_jamming_fnc_serverMayChange
 *
 * Public: No
 */

params [["_sender", -1, [0]], ["_id", "", [""]]];

if (_sender == SERVER_OWNER) exitWith { true };
if ((GVAR(owners) getOrDefault [_id, -1]) == _sender) exitWith { true };
if ((admin _sender) == 2) exitWith { true };

private _index = allPlayers findIf {owner _x == _sender};
_index != -1 && {!isNull getAssignedCuratorLogic (allPlayers select _index)}
