#include "script_component.hpp"
/*
 * Author: TRE
 * Server, once a second: 406 MHz messages. Those of the side that switched the beacon on get its position, nobody else
 * hears of it. Without a view of the sky the message waits until there is one.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * None
 *
 * Example:
 * [] call tre_sys_beacon_fnc_satellite
 *
 * Public: No
 */

if (count GVAR(alerts) == 0) exitWith {};
private _now = diag_tickTime;
{
    private _serial = _x;
    private _index = GVAR(sources) findIf {(_x select 5) == _serial && {SENDS_406(_x select 6)}};
    if (_index < 0) then {
        GVAR(alerts) deleteAt _serial;
    } else {
        private _alert = GVAR(alerts) get _serial;
        _alert params ["_side", "_name", "_next"];
        private _source = GVAR(sources) select _index select 0;
        if (GVAR(satellite) && {_now >= _next} && {[_source] call FUNC(skyView)}) then {
            _alert set [2, _now + ALERT_INTERVAL];
            private _rescuers = allPlayers select {side group _x == _side};
            if (_rescuers isNotEqualTo []) then {
                [QGVAR(satelliteAlert), [_serial, _name, getPosASL _source], _rescuers] call CBA_fnc_targetEvent;
            };
        };
    };
} forEach keys GVAR(alerts);
