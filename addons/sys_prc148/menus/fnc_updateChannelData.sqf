#include "..\script_component.hpp"
/*
 * Author: ACRE2Team
 * SHORT DESCRIPTION
 *
 * Arguments:
 * 0: ARGUMENT ONE <TYPE>
 * 1: ARGUMENT TWO <TYPE>
 *
 * Return Value:
 * RETURN VALUE <TYPE>
 *
 * Example:
 * [ARGUMENTS] call tre_sys_prc148_fnc_updateChannelData
 *
 * Public: No
 */

params ["_newVal", "_entry"];
_entry params ["_key", "_oldVal"];

private _channelNumber = ["getCurrentChannel"] call GUI_DATA_EVENT;
private _channel = HASHLIST_SELECT(GET_STATE("channels"),_channelNumber);
if (_key == "frequencyRX" || {_key == "frequencyTX"}) then {
    // Entered as digits, the last five behind the decimal point. Above 167.77216 MHz a number cannot hold all of them, so
    // the steps are checked on the part behind the point.
    private _fnc_toMHz = {(parseNumber (_this select [0, count _this - 5])) + (parseNumber (_this select [count _this - 5])) / 100000};
    private _spacing = [500, 625] select (HASH_GET(_channel,"modulation") == "NB");
    private _inSteps = (parseNumber (_newVal select [count _newVal - 5])) % _spacing == 0;
    _oldVal = _oldVal call _fnc_toMHz;
    _newVal = _newVal call _fnc_toMHz;
    if (!_inSteps || {_newVal != 0 && {_newVal > 512 || {_newVal < 30}}}) then {
        _newVal = _oldVal;
    };
};
// Refused or unchanged: leave the other values of the channel alone, too
if (_newVal isEqualTo _oldVal) exitWith {};

switch _key do {
    case "frequencyRX": {
        HASH_SET(_channel,"frequencyTX",_newVal);
    };
    case "CTCSSRx": {
        HASH_SET(_channel,"CTCSSTx",_newVal);
    };
    case "modulation": {
        if (_newVal == "AM") then {
            private _power = HASH_GET(_channel,"power");
            if (_power != 1000 && {_power != 5000}) then {
                HASH_SET(_channel,"power",1000);
            };
            HASH_SET(_channel,"CTCSSTx",0);
            HASH_SET(_channel,"CTCSSRx",0);
        };
        if (_newVal == "NB") then {
            HASH_SET(_channel,"encryption",0);
        };
    };
};
HASH_SET(_channel,_key,_newVal);
["setChannelData", [_channelNumber, _channel]] call GUI_DATA_EVENT;
