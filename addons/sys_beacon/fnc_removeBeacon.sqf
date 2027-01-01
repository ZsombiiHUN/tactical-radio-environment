#include "script_component.hpp"
// Server only. Example: [wreck] call tre_api_fnc_removeBeacon
if (!isServer || {isRemoteExecuted && {remoteExecutedOwner != 2}}) exitWith {false};
params [["_source", objNull, [objNull]]];
if (isNull _source) exitWith {false};
private _index = GVAR(sources) findIf {(_x select 0) isEqualTo _source};
if (_index < 0) exitWith {false};

GVAR(sources) deleteAt _index;
publicVariable QGVAR(sources);
true
