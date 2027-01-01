#include "script_component.hpp"
/*
 * Author: TRE
 * Missions call it as tre_api_fnc_setBeaconBattery.
 * Server: puts a fresh battery into a mission beacon. A weak one makes the signal drop out for some seconds now and
 * then. One with an end does so in its last fifth, then the beacon switches off. It only runs down while the beacon is on.
 *
 * Arguments:
 * 0: Object <OBJECT>
 * 1: Weak <BOOL> (default: true)
 * 2: Battery life in minutes, 0 for no end, at most 180 <NUMBER> (default: 0)
 *
 * Return Value:
 * Done <BOOL>
 *
 * Example:
 * [wreck, true, 30] call tre_sys_beacon_fnc_setBeaconBattery
 *
 * Public: Yes
 */

if (!isServer || {isRemoteExecuted && {remoteExecutedOwner != 2}}) exitWith {false};
params [["_source", objNull, [objNull]], ["_weak", true, [true]], ["_minutes", 0, [0]]];
if (isNull _source || {!finite _minutes} || {_minutes < 0} || {_minutes > BATTERY_MAX}) exitWith {false};
private _index = GVAR(sources) findIf {(_x select 0) isEqualTo _source};
if (_index < 0 || {GVAR(sources) select _index select 4}) exitWith {false};

private _entry = GVAR(sources) select _index;
_entry set [7, false];
_entry set [8, [_weak, _minutes]];
if (_weak || {_minutes > 0}) then {
    GVAR(batteries) set [_entry select 5, [_minutes * 60, diag_tickTime + BATTERY_GOOD]];
} else {
    GVAR(batteries) deleteAt (_entry select 5);
};
publicVariable QGVAR(sources);
true
