#include "script_component.hpp"
/*
 * Author: TRE contributors
 * Finishes the recording of a radio transmission.
 *
 * Arguments:
 * 0: Talker <OBJECT>
 *
 * Return Value:
 * None
 *
 * Example:
 * [player] call tre_sys_report_fnc_stopTransmission
 *
 * Public: No
 */

params ["_unit"];

private _key = _unit getVariable [QGVAR(key), -1];
private _found = GVAR(active) get _key;
if (isNil "_found") exitWith {};

GVAR(active) deleteAt _key;
GVAR(queue) deleteAt (GVAR(queue) find _key);

private _entry = _found select 1;
private _duration = diag_tickTime - (_entry select ENTRY_START);
_entry set [ENTRY_DURATION, _duration];

// Radio data and signal are still there when the stop events are raised. Only needed if no check came before.
if ((_entry select ENTRY_KIND) == "FROM" && {_duration >= SETTLE_TIME} && {count (_entry select ENTRY_CODES) == 0}) then {
    [_unit, _entry] call FUNC(checkTransmission);
};
if ((_entry select ENTRY_TX_DATA) isEqualTo []) then {
    private _txId = _entry select ENTRY_TX;
    if ([_txId] call EFUNC(sys_radio,radioExists)) then {
        _entry set [ENTRY_TX_DATA, [[_txId, "getCurrentChannelData"] call EFUNC(sys_data,dataEvent), true] call FUNC(readChannel)];
    };
};

GVAR(entries) pushBack _entry;
if (count GVAR(entries) > MAX_ENTRIES) then {
    GVAR(entries) deleteAt 0;
};
