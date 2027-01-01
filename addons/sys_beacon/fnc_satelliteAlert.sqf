#include "script_component.hpp"
/*
 * Author: TRE
 * A 406 MHz message of an own beacon: its position, whose it is and the time go on this player's map.
 *
 * Arguments:
 * 0: Registration number of the beacon <NUMBER>
 * 1: Name of its owner <STRING>
 * 2: Position ASL <ARRAY>
 *
 * Return Value:
 * None
 *
 * Example:
 * [1, "Miller", getPosASL player] call tre_sys_beacon_fnc_satelliteAlert
 *
 * Public: No
 */

params ["_serial", "_name", "_position"];
if (!hasInterface) exitWith {};
private _marker = format ["%1_%2", QGVAR(alert), _serial];
if !(_serial in GVAR(alertTimes)) then {
    createMarkerLocal [_marker, _position];
    _marker setMarkerTypeLocal "mil_warning";
    _marker setMarkerColorLocal "ColorOrange";
    systemChat format [localize LSTRING(alert), _name, mapGridPosition _position];
};
_marker setMarkerPosLocal _position;
_marker setMarkerTextLocal format ["406 %1 %2", _name, [dayTime, "HH:MM"] call BIS_fnc_timeToString];

private _time = diag_tickTime;
GVAR(alertTimes) set [_serial, _time];
[{
    params ["_serial", "_marker", "_time"];
    if ((GVAR(alertTimes) getOrDefault [_serial, -1]) != _time) exitWith {};
    GVAR(alertTimes) deleteAt _serial;
    deleteMarkerLocal _marker;
}, [_serial, _marker, _time], ALERT_KEEP] call CBA_fnc_waitAndExecute;
