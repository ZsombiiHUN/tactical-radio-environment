#include "script_component.hpp"
/*
 * Author: TRE contributors
 * Notes why a running transmission is heard or not. Of several radios, the one closest to hearing it counts.
 *
 * Arguments:
 * 0: Talker <OBJECT>
 * 1: Recorded transmission, changed in place <ARRAY>
 *
 * Return Value:
 * None
 *
 * Example:
 * [_unit, _entry] call tre_sys_report_fnc_checkTransmission
 *
 * Public: No
 */

params ["_unit", "_entry"];

if (diag_tickTime - GVAR(receiversTime) >= RECEIVERS_MAX_AGE) then {
    [] call FUNC(updateReceivers);
};

private _txId = _entry select ENTRY_TX;
private _best = [100, "noRadio", 0, []];
private _rxId = "";
if ([_txId] call EFUNC(sys_radio,radioExists)) then {
    private _tx = [[_txId, "getCurrentChannelData"] call EFUNC(sys_data,dataEvent), true] call FUNC(readChannel);
    _entry set [ENTRY_TX_DATA, _tx];
    {
        private _result = [_unit, _txId, _tx, _x] call FUNC(checkLink);
        if ((_result select 0) < (_best select 0)) then {
            _best = _result;
            _rxId = _x select 0;
        };
        if ((_best select 0) == 0) then { break; };
    } forEach GVAR(receivers);
} else {
    _best = [0, "unknownRadio", 0, []];
};

_best params ["", "_code", "_dbm", "_rx"];
_entry set [ENTRY_RX, _rxId];
_entry set [ENTRY_RX_DATA, _rx];
private _codes = _entry select ENTRY_CODES;
_codes set [_code, (_codes getOrDefault [_code, 0]) + 1];
if (_dbm < 0 && {_dbm > -500}) then {
    (_entry select ENTRY_DBM) params [["_low", _dbm], ["_high", _dbm]];
    _entry set [ENTRY_DBM, [_low min _dbm, _high max _dbm]];
};
