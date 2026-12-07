#include "script_component.hpp"
/*
 * Author: TRE
 * Server (event tre_sys_jamming_setJammer): adds, changes or (empty entry) removes a global jammer and publishes the
 * list to everyone, joining players included.
 *
 * Arguments:
 * 0: Jammer ID <STRING>
 * 1: Jammer entry (fnc_addJammer), [] to remove <ARRAY>
 *
 * Return Value:
 * None
 *
 * Example:
 * ["tre_jammer_2_1", []] call tre_sys_jamming_fnc_serverSetJammer
 *
 * Public: No
 */

if (!isServer) exitWith {};
params [["_id", "", [""]], ["_entry", [], [[]]]];
if (_id isEqualTo "") exitWith {};

if (_entry isEqualTo []) then {
    GVAR(globalJammers) deleteAt _id;
} else {
    GVAR(globalJammers) set [_id, _entry];
};
publicVariable QGVAR(globalJammers);
GVAR(version) = GVAR(version) + 1;
TRACE_2("global jammer set",_id,_entry);
