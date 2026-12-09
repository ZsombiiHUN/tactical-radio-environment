#include "script_component.hpp"
/*
 * Author: TRE
 * Squelch level of a radio, as its fnc_handleMultipleTransmissions uses it: tre_squelchBase plus the squelch value of
 * the current channel or of the radio's state (tre_squelchSource).
 *
 * Arguments:
 * 0: Radio ID <STRING>
 *
 * Return Value:
 * Squelch level (dBm) <NUMBER>
 *
 * Example:
 * ["ACRE_PRC152_ID_1"] call tre_sys_jamming_fnc_getSquelchLevel
 *
 * Public: No
 */

params ["_radioId"];

private _config = configFile >> "CfgAcreComponents" >> ([_radioId] call EFUNC(sys_radio,getRadioBaseClassname));
private _level = getNumber (_config >> "tre_squelchBase");
private _source = getText (_config >> "tre_squelchSource");

private _squelch = nil;
switch (_source) do {
    case "state": {
        _squelch = [_radioId, "getState", "squelch"] call EFUNC(sys_data,dataEvent);
    };
    case "channel": {
        private _channels = [_radioId, "getState", "channels"] call EFUNC(sys_data,dataEvent);
        private _channelNumber = [_radioId, "getCurrentChannel"] call EFUNC(sys_data,dataEvent);
        if (!isNil "_channels" && {_channels isEqualType []} && {!isNil "_channelNumber"} && {_channelNumber isEqualType 0}
            && {_channelNumber >= 0} && {_channelNumber < count _channels}) then {
            private _channel = HASHLIST_SELECT(_channels,_channelNumber);
            _squelch = HASH_GET(_channel,"squelch");
        };
    };
};

if (!isNil "_squelch" && {_squelch isEqualType 0}) then {
    _level = _level + _squelch;
};

_level
