#include "script_component.hpp"
/*
 * Author: TRE
 * Missions call it as tre_api_fnc_addBeacon.
 * Server: makes an object a beacon that sends a homing signal. One beacon per living object.
 *
 * Arguments:
 * 0: Object <OBJECT>
 * 1: Frequency, or one to four frequencies, 30 to 512 MHz <NUMBER, ARRAY> (default: [121.5, 243])
 * 2: Power, 1 to 5000 mW <NUMBER> (default: 500)
 * 3: On <BOOL> (default: true)
 *
 * Return Value:
 * Done, false on bad arguments or when the object is a beacon already <BOOL>
 *
 * Example:
 * [wreck, [121.5, 243], 500] call tre_sys_beacon_fnc_addBeacon
 *
 * Public: Yes
 */

if (!isServer || {isRemoteExecuted && {remoteExecutedOwner != 2}}) exitWith {false};
if !(_this isEqualType []) exitWith {false};
// A wrong type would silently become the default
private _wrong = false;
{
    if (_forEachIndex < 4 && {!(_x isEqualTypeAny ([[objNull], [0, []], [0], [true]] select _forEachIndex))}) exitWith {_wrong = true};
} forEach _this;
if (_wrong) exitWith {false};
params [
    ["_source", objNull, [objNull]],
    ["_frequencies", HOMING_MHZ, [0, []]],
    ["_power", BEACON_MW, [0]],
    ["_enabled", true, [true]]
];
if (_frequencies isEqualType 0) then { _frequencies = [_frequencies] };
if (!alive _source || {_frequencies isEqualTo []} || {count _frequencies > 4} || {!(_frequencies isEqualTypeAll 0)}
    || {_frequencies findIf {!finite _x || {_x < 30} || {_x > 512}} >= 0}
    || {!finite _power} || {_power < 1 || {_power > 5000}}
    || {GVAR(sources) findIf {(_x select 0) isEqualTo _source} >= 0}) exitWith {false};

GVAR(serial) = GVAR(serial) + 1;
GVAR(sources) pushBack [_source, +_frequencies, _power, _enabled, false, GVAR(serial), MODE_2BCN];
publicVariable QGVAR(sources);
true
