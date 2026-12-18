#include "script_component.hpp"
/*
 * Author: TRE contributors
 * Collect in-band analog receivers that are idle and can play jammer noise.
 *
 * Arguments:
 * 0: Radio ID <STRING>
 *
 * Return Value:
 * Entries of [receiver key, frequency, squelch, volume gain, ear] <ARRAY>
 *
 * Example:
 * ["ACRE_PRC163_ID_1"] call tre_sys_jamming_fnc_getIdleReceivers
 *
 * Public: No
 */

params ["_radioId"];

private _idle = [];
{
    private _channel = _x;
    private _frequency = HASH_GET(_channel,"frequencyRX");
    private _encrypted = HASH_GET(_channel,"encryption");
    if (!isNil "_frequency" && {isNil "_encrypted" || {_encrypted != 1}}) then {
        private _audio = _channel getVariable ["receiverAudio", []];
        private _key = _audio param [0, _radioId];
        private _receiving = (diag_tickTime - SCRATCH_GET_DEF(_key,"lastSignalTime",-100) < NOISE_RECEIVE_HOLD)
            && {SCRATCH_GET_DEF(_key,"receivingSignal",0) > 0};
        if (!_receiving) then {
            if (_audio isEqualTo []) then {
                private _volume = [_radioId, "getVolume"] call EFUNC(sys_data,dataEvent);
                private _ear = [_radioId, "getState", "ACRE_INTERNAL_RADIOSPATIALIZATION"] call EFUNC(sys_data,dataEvent);
                _idle pushBack [_key, _frequency, [_radioId] call FUNC(getSquelchLevel), _volume, if (isNil "_ear") then {0} else {_ear}];
            } else {
                private _base = [_radioId] call EFUNC(sys_radio,getRadioBaseClassname);
                private _level = getNumber (configFile >> "CfgAcreComponents" >> _base >> "tre_squelchBase");
                _idle pushBack [_key, _frequency, _level + (_channel getVariable ["squelch", 0]), _audio select 1, _audio select 2];
            };
        };
    };
} forEach ([_radioId] call EFUNC(sys_radio,getReceiveChannelData));
_idle
