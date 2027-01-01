#include "script_component.hpp"
/*
 * Author: TRE
 * Server, once a second: runs the batteries of the mission beacons down and makes weak ones drop out (fnc_setBeaconBattery).
 *
 * Arguments:
 * 0: Seconds since the last call <NUMBER>
 *
 * Return Value:
 * None
 *
 * Example:
 * [1] call tre_sys_beacon_fnc_batteries
 *
 * Public: No
 */

if (count GVAR(batteries) == 0) exitWith {};
params ["_passed"];
private _now = diag_tickTime;
private _changed = false;
{
    private _serial = _x;
    private _index = GVAR(sources) findIf {(_x select 5) == _serial};
    if (_index < 0) then {
        GVAR(batteries) deleteAt _serial;
    } else {
        private _entry = GVAR(sources) select _index;
        if (_entry select 3) then {
            (_entry select 8) params ["_weak", "_minutes"];
            private _battery = GVAR(batteries) get _serial;
            _battery params ["_left", "_next"];
            _left = _left - _passed;
            _battery set [0, _left];
            if (_minutes > 0 && {_left <= 0}) exitWith {
                _entry set [3, false];
                _entry set [7, false];
                GVAR(batteries) deleteAt _serial;
                _changed = true;
            };
            if (_now >= _next && {_weak || {_left < _minutes * 60 * BATTERY_LOW}}) then {
                private _silent = !(_entry select 7);
                _entry set [7, _silent];
                _battery set [1, _now + ([BATTERY_GOOD, BATTERY_GAP] select _silent)];
                _changed = true;
            };
        };
    };
} forEach keys GVAR(batteries);
if (_changed) then { publicVariable QGVAR(sources) };
