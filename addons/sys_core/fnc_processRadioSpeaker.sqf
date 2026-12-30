#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Calculates the information required by TeamSpeak for a radio speaker.
 *
 * Arguments:
 * 0: Unit to process <OBJECT>
 * 1: List of radio classnames <ARRAY>
 *
 * Return Value:
 * Parameters to send to TeamSpeak  <ARRAY>
 *
 * Example:
 * [unit,["ACRE_PRC343_ID_1"]] call tre_sys_core_fnc_processRadioSpeaker
 *
 * Public: No
 */

#ifdef ENABLE_PERFORMANCE_COUNTERS
    BEGIN_COUNTER(process_radio_speaker);
#endif

private ["_okRadios", "_functionName"];

params ["_unit","_playerRadios"];
TRACE_2("",_unit,_playerRadios);

private _radioId = _unit getVariable [QGVAR(currentSpeakingRadio), ""];
if (_radioId == "") exitWith { [] };

// Workaround #638 - _radioId is nil - TODO investigate further
// Probable source: https://github.com/IDI-Systems/acre2/blob/c03262be2190cd54c3cb5f27d7ca3eddf7270506/addons/sys_core/fnc_remoteStartSpeaking.sqf#L107
if (isNil "_radioId") exitWith { [] };

// Radios do not work underwater: no reception while the listener's head is under (spectator cameras exempt)
if (GVAR(underwaterRadio) && {!ACRE_IS_SPECTATOR} && {[acre_player] call FUNC(isHeadUnderwater)}) exitWith { [] };

// Drop a blocked transmitter until their own client releases the key.
if (([_unit] call FUNC(radioBlockedReason)) != "") exitWith { [] };

private _params = [];
#ifdef ENABLE_PERFORMANCE_COUNTERS
    BEGIN_COUNTER(okradio_check);
#endif
private _returns = [];
// The cache is refreshed for every talker when the listener's radios change (speaking_cache_valid), and only for this
// talker when they start or stop a transmission (speakingCacheDirty, set by fnc_remoteStartSpeaking/fnc_remoteStopSpeaking)
// or when the data of the radio they transmit on changes (fnc_radioDataChanged)
private _cacheValid = GVAR(speaking_cache_valid) && {!(_unit getVariable [QGVAR(speakingCacheDirty), true])} && {HASH_HASKEY(GVAR(coreCache),"okRadios"+_radioId)};
if (!_cacheValid) then {
    _okRadios = [[_radioId], _playerRadios, false] call EFUNC(sys_modes,checkAvailability);

    #ifdef ENABLE_PERFORMANCE_COUNTERS
        END_COUNTER(okradio_check);
    #endif
    _okRadios = (_okRadios select 0) select 1;

    private _transmittingRadioData = [_radioId, "getCurrentChannelData"] call EFUNC(sys_data,dataEvent);
    private _mode = HASH_GET(_transmittingRadioData,"mode");
    _functionName = getText(configFile >> "CfgAcreRadioModes" >> _mode >> "speaking");
    HASH_SET(GVAR(coreCache),"okRadios"+_radioId,_okRadios);
    HASH_SET(GVAR(coreCache),"modefunction"+_radioId,_functionName);
    _unit setVariable [QGVAR(speakingCacheDirty), false];

} else {
    _okRadios = HASH_GET(GVAR(coreCache),"okRadios"+_radioId);
    _functionName = HASH_GET(GVAR(coreCache),"modefunction"+_radioId);
};


if (_okRadios isNotEqualTo []) then {
    #ifdef ENABLE_PERFORMANCE_COUNTERS
        BEGIN_COUNTER(okradio_loop);
    #endif
    {
        private _cachedSampleTime = _unit getVariable [format["ACRE_%1CachedSampleTime", _x], -1];
        private _cachedParams = _unit getVariable [format ["ACRE_%1CachedSampleParams", _x], []];

        // Also recompute when the speaker switched to another transmitting radio since the sample was cached
        if (time > _cachedSampleTime || {!_cacheValid} || {(_cachedParams param [0, ""]) != _radioId}) then {
            #ifdef ENABLE_PERFORMANCE_COUNTERS
                BEGIN_COUNTER(signal_mode_function);
            #endif
            private _returnData = [_unit, _radioid, acre_player, _x] call CALLSTACK_NAMED((missionNamespace getVariable _functionName),_functionName);
            // DATA STRUCTURE: _returnData = [txRadioId, rxRadioId, signalQuality, distortionModel]
            #ifdef ENABLE_PERFORMANCE_COUNTERS
                END_COUNTER(signal_mode_function);
            #endif
            private _eventReturn = [_x, "handleSignalData", +_returnData] call EFUNC(sys_data,transEvent);
            if (!isNil "_eventReturn") then {
                _returnData = _eventReturn;
            };
            _unit setVariable [format["ACRE_%1CachedSampleData", _x], _returnData];
            _returnData params ["_transmittingRadioId","_receivingRadioid","_signalQuality","_signalDb",["_signalModel", 0]];

            // Every talker and receiver pair keeps its own place in the sample period. Samples taken together (all talkers
            // after a refresh of the cache) would otherwise all be due in the same pass again and again. The golden ratio
            // spreads any number of pairs evenly.
            private _phaseVar = format ["ACRE_%1SamplePhase", _x];
            private _phase = _unit getVariable _phaseVar;
            if (isNil "_phase") then {
                GVAR(samplePhase) = (GVAR(samplePhase) + 0.618034) % 1;
                _phase = GVAR(samplePhase);
                _unit setVariable [_phaseVar, _phase];
            };
            private _nextTime = time + SIGNAL_SAMPLE_PERIOD - ((time + _phase * SIGNAL_SAMPLE_PERIOD) % SIGNAL_SAMPLE_PERIOD);
            if (_signalDb isEqualTo -992) then { _nextTime = 0; }; // force recheck next time as data hasn't returned yet.
            _unit setVariable [format["ACRE_%1CachedSampleTime", _x], _nextTime];


            private _radioVolume = [_receivingRadioid, "getVolume"] call EFUNC(sys_data,dataEvent);
            _radioVolume = [_x, _radioVolume] call EFUNC(sys_intercom,modifyRadioVolume);

            private _isLoudspeaker = [_receivingRadioid, "isExternalAudio"] call EFUNC(sys_data,dataEvent);

            // Radios of the link for the plugin's radio sound, packed into the signal model value:
            // digital (0/1) + 2 * transmitter + 32 * receiver + 512 * loudspeaker (tre::dsp::packRadioSetup)
            private _rxModel = [_receivingRadioid] call FUNC(radioSoundModel);
            private _speakerModel = _rxModel;
            if (_isLoudspeaker) then {
                // a radio mounted in a vehicle (rack) plays through the vehicle's speaker
                private _rackId = [_receivingRadioid] call EFUNC(sys_rack,getRackFromRadio);
                private _radioObject = if (_rackId isEqualTo "") then {
                    [_receivingRadioid] call EFUNC(sys_radio,getRadioObject)
                } else {
                    [_rackId] call EFUNC(sys_rack,getVehicleFromRack)
                };
                if (!isNil "_radioObject" && {_radioObject isEqualType objNull} && {!isNull _radioObject}
                    && {_radioObject isKindOf "AllVehicles"} && {!(_radioObject isKindOf "CAManBase")}) then {
                    _speakerModel = TRE_SOUND_VEHICLE_SPEAKER;
                };
            };
            _signalModel = parseNumber (_signalModel isEqualTo 1) + 2 * ([_transmittingRadioId] call FUNC(radioSoundModel)) + 32 * _rxModel + 512 * _speakerModel;
            private _spatialArray = [0,0,0];
            if (!_isLoudspeaker) then {
                private _spatial = [_receivingRadioid, "getSpatial"] call EFUNC(sys_data,dataEvent);
                _spatialArray = [_spatial, 0, 0];
            };
            // FULL DUPLEX radios, shouldn't be able to hear themselves.

            // Plugin values per radio: volume, signal quality, signal model (radios, see above), loudspeaker, position, occlusion
            _params = [_transmittingRadioId, _receivingRadioid, [_signalQuality, _signalDb], [_radioVolume, _signalQuality, _signalModel, _isLoudspeaker, _spatialArray, 1]];
            _unit setVariable [format ["ACRE_%1CachedSampleParams", _x], _params];
        } else {
            _params = _cachedParams;
        };
        if (!GVAR(fullDuplex) || {_x != _radioid}) then {
            _returns pushBack _params;
        };
    } forEach _okRadios;
    #ifdef ENABLE_PERFORMANCE_COUNTERS
        END_COUNTER(okradio_loop);
    #endif
};
#ifdef ENABLE_PERFORMANCE_COUNTERS
    END_COUNTER(process_radio_speaker);
#endif

_returns
