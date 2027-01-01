#include "script_component.hpp"
/*
 * Register one mission beacon per object on the server. Returns false on
 * invalid input or duplicate registration. Example: [wreck, 243, 500] call tre_api_fnc_addBeacon
 */
if (!isServer || {isRemoteExecuted && {remoteExecutedOwner != 2}}) exitWith {false};
private _types = [objNull, 0, 0, true];
if !(_this isEqualType [] && {count _this > 0} && {_this isEqualTypeArray (_types select [0, count _this])}) exitWith {false};
params [
    ["_source", objNull, [objNull]],
    ["_frequency", GUARD_MHZ, [0]],
    ["_power", BEACON_MW, [0]],
    ["_enabled", true, [true]]
];
if (!alive _source || {!finite _frequency} || {_frequency < 30 || {_frequency > 512}}
    || {!finite _power} || {_power < 1 || {_power > 5000}}
    || {GVAR(sources) findIf {(_x select 0) isEqualTo _source} >= 0}) exitWith {false};

GVAR(serial) = GVAR(serial) + 1;
GVAR(sources) pushBack [_source, _frequency, _power, _enabled, false, GVAR(serial)];
publicVariable QGVAR(sources);
true
