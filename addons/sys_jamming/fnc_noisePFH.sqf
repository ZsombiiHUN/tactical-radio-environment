#include "script_component.hpp"
/*
 * Author: TRE
 * Every NOISE_INTERVAL s: the player's analog radios whose squelch is held open by jamming hiss even when nobody
 * transmits (the "you are being jammed" tell). The plugin plays the radio's own receiver noise (setRadioNoise); a
 * radio stops when the jamming no longer opens its squelch (move away, get behind a hill, change frequency, raise
 * the squelch), when it receives a transmission or transmits, or when it is off.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * None
 *
 * Example:
 * [] call tre_sys_jamming_fnc_noisePFH
 *
 * Public: No
 */

private _noisy = createHashMap;

if (GVAR(enabled) && {!isNull acre_player} && {alive acre_player} && {([] call FUNC(getActiveJammers)) isNotEqualTo []}) then {
    {
        private _radioId = _x;
        private _receiving = (diag_tickTime - SCRATCH_GET_DEF(_radioId,"lastSignalTime",-100) < NOISE_RECEIVE_HOLD)
            && {SCRATCH_GET_DEF(_radioId,"receivingSignal",0) > 0};
        private _digitalOnly = getNumber (configFile >> "CfgWeapons" >> _radioId >> "tre_digitalVoiceOnly") == 1;
        if (!_receiving && {!_digitalOnly} && {!SCRATCH_GET_DEF(_radioId,"PTTDown",false)}
            && {([_radioId, "getOnOffState"] call EFUNC(sys_data,dataEvent)) == 1}) then {
            private _channel = [_radioId, "getCurrentChannelData"] call EFUNC(sys_data,dataEvent);
            private _encryption = HASH_GET(_channel,"encryption");
            private _f = HASH_GET(_channel,"frequencyRX");
            if ((isNil "_encryption" || {_encryption != 1}) && {!isNil "_f"}) then {
                private _jamming = [_radioId, _f] call FUNC(getJamming);
                if (_jamming > JAM_NONE) then {
                    private _baseClass = [_radioId] call EFUNC(sys_radio,getRadioBaseClassname);
                    private _noiseFloor = getNumber (configFile >> "CfgAcreComponents" >> _baseClass >> "sensitivityMin");
                    _noiseFloor = 10 * log (10 ^ (_noiseFloor / 10) + 10 ^ (_jamming / 10));
                    private _above = _noiseFloor - ([_radioId] call FUNC(getSquelchLevel));
                    if (_above > 0) then {
                        // Just past the squelch some quieting is left; NOISE_FULL_ABOVE_SQUELCH dB above it, all noise
                        private _quality = 0.4 * (1 - (_above / NOISE_FULL_ABOVE_SQUELCH)) max 0;

                        private _isWorld = [_radioId, "isExternalAudio"] call EFUNC(sys_data,dataEvent);
                        private _volume = ([_radioId, "getVolume"] call EFUNC(sys_data,dataEvent)) * EGVAR(sys_core,globalVolume);
                        private _position = [0, 0, 0];
                        private _speakerModel = [_radioId] call EFUNC(sys_core,radioSoundModel);
                        private _rxModel = _speakerModel;
                        if (_isWorld) then {
                            // Heard through the radio's or the vehicle's loudspeaker, like fnc_playRadioSound
                            _position = [_radioId, "getExternalAudioPosition"] call EFUNC(sys_data,physicalEvent);
                            private _radioObject = [_radioId] call EFUNC(sys_radio,getRadioObject);
                            private _rackId = [_radioId] call EFUNC(sys_rack,getRackFromRadio);
                            if (_rackId != "") then {
                                _radioObject = [_rackId] call EFUNC(sys_rack,getVehicleFromRack);
                            };
                            if (!isNil "_radioObject" && {_radioObject isEqualType objNull} && {!isNull _radioObject}) then {
                                _volume = _volume * (1 - ([_radioObject] call EFUNC(sys_attenuate,getUnitAttenuate))) ^ 3;
                                if (_radioObject isKindOf "AllVehicles" && {!(_radioObject isKindOf "CAManBase")}) then {
                                    _speakerModel = TRE_SOUND_VEHICLE_SPEAKER;
                                };
                            };
                            _volume = _volume * ([_position, ACRE_LISTENER_POS, acre_player] call EFUNC(sys_core,findOcclusion)) ^ 3;
                        } else {
                            private _ear = [_radioId, "getState", "ACRE_INTERNAL_RADIOSPATIALIZATION"] call EFUNC(sys_data,dataEvent);
                            if (isNil "_ear") then { _ear = 0; };
                            _position = [_ear * 2, 0, 0];
                            // On the headset: quieter while it is lowered, like the voices
                            _volume = [_volume] call EFUNC(sys_core,headsetVolume);
                        };
                        // Analog, the radio's own receiver and speaker (tre::dsp::packRadioSetup)
                        private _setup = 2 * _rxModel + 32 * _rxModel + 512 * _speakerModel;

                        ["setRadioNoise", [_radioId, _quality, (_volume max 0) min 1, _position, _isWorld, _setup, _isWorld]] call EFUNC(sys_rpc,callRemoteProcedure);
                        _noisy set [_radioId, true];
                    };
                };
            };
        };
    } forEach ([] call EFUNC(sys_data,getPlayerRadioList));
};

// Radios that stopped hissing
{
    if !(_x in _noisy) then {
        ["setRadioNoise", [_x, -1, 0, [0, 0, 0], false, 0, false]] call EFUNC(sys_rpc,callRemoteProcedure);
    };
} forEach (keys GVAR(noisyRadios));

GVAR(noisyRadios) = _noisy;
