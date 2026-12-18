#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Checks if two radios in singleChannel or singleChannelPRR mode can "hear" eachother. A receiving radio with several
 * receivers (multi-channel radio, tre_sys_radio_fnc_receiverCount) hears when any of its receivers matches.
 *
 * Arguments:
 * 0: Radio ID one <STRING>
 * 1: Radio ID two <STRING>
 *
 * Return Value:
 * TRUE if match <BOOL>
 *
 * Example:
 * ["_radioId1","_radioId2"] call tre_sys_modes_fnc_sc_muting
 *
 * Public: No
 */

params ["_radioId1", "_radioId2"];

private _radioTxData = [_radioId1, "getCurrentChannelData"] call EFUNC(sys_data,dataEvent);
private _mode1 = HASH_GET(_radioTxData,"mode");
if (_mode1 != "singleChannel" && {_mode1 != "singleChannelPRR"}) exitWith {false};
private _freq1 = HASH_GET(_radioTxData,"frequencyTX");

private _match = false;
{
    if (HASH_GET(_x,"mode") == _mode1 && {HASH_GET(_x,"frequencyRX") == _freq1}) exitWith {
        _match = true;
    };
} forEach ([_radioId2] call EFUNC(sys_radio,getReceiveChannelData));

_match
