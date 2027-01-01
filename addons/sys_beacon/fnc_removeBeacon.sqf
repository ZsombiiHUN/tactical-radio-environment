#include "script_component.hpp"
/*
 * Author: TRE
 * Missions call it as tre_api_fnc_removeBeacon.
 * Server: the object is no longer a beacon.
 *
 * Arguments:
 * 0: Object <OBJECT>
 *
 * Return Value:
 * Done <BOOL>
 *
 * Example:
 * [wreck] call tre_sys_beacon_fnc_removeBeacon
 *
 * Public: Yes
 */

if (!isServer || {isRemoteExecuted && {remoteExecutedOwner != 2}}) exitWith {false};
params [["_source", objNull, [objNull]]];
if (isNull _source) exitWith {false};
private _index = GVAR(sources) findIf {(_x select 0) isEqualTo _source};
if (_index < 0) exitWith {false};

GVAR(sources) deleteAt _index;
publicVariable QGVAR(sources);
true
