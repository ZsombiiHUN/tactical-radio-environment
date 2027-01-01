#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Sets up the the per frame event handler for processing all the speaking data which in turn will send data to TeamSpeak.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * None
 *
 * Example:
 * [] call tre_sys_core_fnc_speaking
 *
 * Public: No
 */

if (time == 0) exitWith {};

// Call update self
[] call FUNC(updateSelf);

// Follow the keyed receiver even when the player changes radio focus during PTT.
if (GVAR(pttKeyDown) && {ACRE_BROADCASTING_RADIOID != ""}) then {
    private _ear = [ACRE_BROADCASTING_RADIOID, "getSpatial"] call EFUNC(sys_data,dataEvent);
    if (!isNil "_ear" && {_ear != GVAR(monitorEar)}) then {
        GVAR(monitorEar) = _ear;
        ["setSetting", ["monitorEar", _ear]] call EFUNC(sys_rpc,callRemoteProcedure);
    };
};

private _radioParamsSorted = [[],[]];

#ifdef ENABLE_PERFORMANCE_COUNTERS
    if (GVAR(speaking_cache_valid)) then {
        BEGIN_COUNTER(speaking_loop);
    };
#endif

private _sentMicRadios = [];
private _receiverIds = [];
private _showNames = GVAR(allowTalkers) && {GVAR(showTalkers)};
private _talkers = [];
if (GVAR(keyedMicRadios) isNotEqualTo []) then {

    #ifdef ENABLE_PERFORMANCE_COUNTERS
        BEGIN_COUNTER(speaking_loop_with_transmissions);
        BEGIN_COUNTER(signal_code);
    #endif

    // if ((time >= GVAR(lastRadioTime) || {GVAR(lastKeyCount) != count GVAR(keyedMicRadios) })) then {
    // GVAR(lastKeyCount) = count GVAR(keyedMicRadios);
    private ["_playerRadios"];
    // A transmission starting no longer refreshes the cache of every talker, so the listener's radio list (inventory,
    // racks, external radios) is checked once a second: when it changed, everything is refreshed
    if (!GVAR(speaking_cache_valid) || {time >= GVAR(playerRadiosCheckTime)}) then {
        _playerRadios = [] call EFUNC(sys_data,getPlayerRadioList);
        _playerRadios = _playerRadios - GVAR(nearRadios);
        _playerRadios append GVAR(nearRadios);
        if (_playerRadios isNotEqualTo (GVAR(coreCache) getVariable ["playerRadios", []])) then {
            GVAR(speaking_cache_valid) = false;
        };
        if (!GVAR(speaking_cache_valid)) then {
            // Also covers what this pass does not process: radios that receive nothing at the moment and skipped talkers
            {
                HASH_REM(GVAR(coreCache),"on" + _x);
            } forEach _playerRadios;
            {
                _x setVariable [QGVAR(speakingCacheDirty), true];
            } forEach GVAR(keyedMicRadios);
        };
        HASH_SET(GVAR(coreCache),"playerRadios",_playerRadios);
        GVAR(playerRadiosCheckTime) = time + 1;
    } else {
        _playerRadios = HASH_GET(GVAR(coreCache),"playerRadios");
    };
    // GVAR(lastRadioTime) = time + ((0.25*(count _playerRadios)) min 1);
    private _signalHint = "";

    {
        private _unit = _x;
        if (!IS_MUTED(_unit)) then {
            TRACE_1("Calling processRadioSpeaker",_unit);
            private _returnedRadios = [_unit, _playerRadios] call FUNC(processRadioSpeaker);

            {
                private _params = _x;
                if (_params isNotEqualTo []) then {
                    _params params ["_txId", "_rxId", "_signalData", "_params"];

                    _radioParamsSorted params ["_radios", "_sources"];
                    private _keyIndex = _radios find _rxId;
                    if (_keyIndex == -1) then {
                        _keyIndex = count _radios;
                        _radios set [_keyIndex, _rxId];
                        _sources set [_keyIndex, []];
                    };

                    // NOTE: Since sources is an array, and afterwards, the selectedd element is modified, the original array _radioParamsSorted
                    // is also modified. _sources is "passed" by reference
                    private _txRadios = _sources select _keyIndex;
                    _txRadios pushBack [_unit,_txId,_signalData,_params];

                    if (EGVAR(sys_signal,showSignalHint)) then {
                        _signalHint = format ["%1%2->%3:\n%4dBm (%5%6)\n", _signalHint, name _unit, _rxId, _signalData select 1, round((_signalData select 0)*100), "%"];
                    };
                };
            } forEach _returnedRadios;
        };
    } forEach GVAR(keyedMicRadios);
    if (_signalHint != "") then {
        hintSilent ("Current transmissions:\n\n" + _signalHint);
    };

    #ifdef ENABLE_PERFORMANCE_COUNTERS
        END_COUNTER(signal_code);
    #endif

    _radioParamsSorted params ["_radios","_sources"];
    GVAR(previousSortedParams) = _radioParamsSorted;

    #ifdef ENABLE_PERFORMANCE_COUNTERS
        if (_radios isNotEqualTo []) then {
            BEGIN_COUNTER(radio_loop);
        };
    #endif

    private _compiledParams = HASH_CREATE;
    {
        private _recRadio = _x;
        if (_recRadio != ACRE_BROADCASTING_RADIOID || {GVAR(fullDuplex)} || {(toLower _recRadio) in ACRE_SPECTATOR_RADIOS}) then {
            #ifdef ENABLE_PERFORMANCE_COUNTERS
                BEGIN_COUNTER(radio_loop_single_radio);
            #endif
            private ["_radioVolume", "_volumeModifier", "_on"];
            if (!GVAR(speaking_cache_valid) || {!HASH_HASKEY(GVAR(coreCache),"on" + _recRadio)}) then {
                _radioVolume = [_recRadio, "getVolume"] call EFUNC(sys_data,dataEvent);

                _volumeModifier = GVAR(globalVolume);
                _on = [_recRadio, "getOnOffState"] call EFUNC(sys_data,dataEvent);
                if (_on == 0) then {
                    _volumeModifier = 0;
                };
                HASH_SET(GVAR(coreCache),"volume" + _recRadio,_radioVolume);
                HASH_SET(GVAR(coreCache),"volumeModifier" + _recRadio,_volumeModifier);
                HASH_SET(GVAR(coreCache),"on" + _recRadio,_on);
            } else {
                _radioVolume = HASH_GET(GVAR(coreCache),"volume" + _recRadio);
                _volumeModifier = HASH_GET(GVAR(coreCache),"volumeModifier" + _recRadio);
                _on = HASH_GET(GVAR(coreCache),"on" + _recRadio);
            };
            if (_on == 1) then {
                #ifdef ENABLE_PERFORMANCE_COUNTERS
                    BEGIN_COUNTER(handleMultipleTransmissions);
                #endif
                // if (!GVAR(speaking_cache_valid)) then {
                private _sourceRadios = _sources select _forEachIndex;
                private _hearableRadios = [_recRadio, "handleMultipleTransmissions", _sourceRadios] call EFUNC(sys_data,transEvent);
                private _bypass = GVAR(fullDuplex) || {(toLower _recRadio) in ACRE_SPECTATOR_RADIOS};
                // A multi-channel radio routes each transmission to one of its receivers, so it handles full duplex and
                // spectating itself (see tre_sys_radio_fnc_receiverCount)
                if (_bypass && {([_recRadio] call EFUNC(sys_radio,receiverCount)) < 2}) then {
                    _hearableRadios = _sourceRadios;
                };
                // HASH_SET(GVAR(coreCache),_recRadio + "hmt_cache",_hearableRadios);
                // } else {
                    // _hearableRadios = HASH_GET(GVAR(coreCache),_recRadio + "hmt_cache");
                // };
                #ifdef ENABLE_PERFORMANCE_COUNTERS
                    END_COUNTER(handleMultipleTransmissions);
                    BEGIN_COUNTER(data_events);
                #endif

                private _radioPos = [0,0,0];
                private _attenuate = 1;
                private _occlusion = 1;
                private _muffle = 1; // occlusion before the volume curve, muffles the loudspeaker in the plugin
                if ([_recRadio, "isExternalAudio"] call EFUNC(sys_data,dataEvent)) then {
                    _radioPos = [_recRadio, "getExternalAudioPosition"] call EFUNC(sys_data,physicalEvent);
                    // there needs to be handling of vehicle attenuation too
                    private _recRadioObject = [_recRadio] call EFUNC(sys_radio,getRadioObject);
                    _attenuate = [_recRadioObject] call EFUNC(sys_attenuate,getUnitAttenuate);
                    _attenuate = (1 - _attenuate)^3;
                    _occlusion = [_radioPos, ACRE_LISTENER_POS, _recRadioObject] call FUNC(findOcclusion);
                    _muffle = _occlusion;
                    _occlusion = _occlusion^3;
                };

                #ifdef ENABLE_PERFORMANCE_COUNTERS
                    END_COUNTER(data_events);
                    BEGIN_COUNTER(hearableRadios);
                #endif

                {
                    _on = [_x select 1, "getOnOffState"] call EFUNC(sys_data,dataEvent);
                    if (_on == 1) then {
                        // Route: [volume, ear, channel label] of the receiver that heard it (multi-channel radios)
                        _x params ["_unit", "", "_signalData", "_params", ["_route", []]];
                        private _gain = _route param [0, _radioVolume];
                        if (!HASH_HASKEY(_compiledParams,netId _unit)) then {
                            HASH_SET(_compiledParams,netId _unit,[]);
                        };
                        private _speakingRadios = HASH_GET(_compiledParams,netId _unit);
                        if (_params select 3) then { // speaker / loudspeaker
                            // Possible sound fix: Always double the distance of the radio for hearing purposes
                            // on external speaker to make it 'distant' like a speaker.
                            // This should be moved to plugin probably.
                            _params set [4, _radioPos];
                            _params set [5, _muffle];
                            _params set [0, _gain * _volumeModifier * _attenuate * _occlusion];
                            TRACE_5("volume (loudspeaker)",_params select 0,_radioVolume,_volumeModifier,_attenuate,_occlusion);
                        } else {
                            private _ear = if (_route isNotEqualTo []) then {_route select 1} else {
                                [_recRadio, "getState", "ACRE_INTERNAL_RADIOSPATIALIZATION"] call EFUNC(sys_data,dataEvent)
                            };
                            if (isNil "_ear") then {
                                _ear = 0;
                            };
                            _params set [4, [_ear*2, 0, 0]];
                            _params set [5, 1];

                            // Scale radio volume for a lowered headset (local copy, so it does not compound per transmitter)
                            // A rack radio comes through the intercom station, whose volume and accent can change at any time
                            private _headsetVolume = [[_recRadio, _gain] call EFUNC(sys_intercom,modifyRadioVolume)] call FUNC(headsetVolume);
                            _params set [0, _headsetVolume];
                            if (GVAR(lowered) && {!GVAR(loweredReminded)} && {_headsetVolume > 0} && {(_signalData select 0) > 0}) then {
                                GVAR(loweredReminded) = true;
                                [localize LSTRING(loweredRx)] call FUNC(radioHint);
                            };
                            TRACE_3("volume (normal)",_params select 0,_headsetVolume,_volumeModifier);
                        };
                        _params set [1, _signalData select 0];
                        if (_showNames && {!_bypass} && {(_params select 0) > 0} && {(_params select 1) > 0}
                            && {!isNull _unit} && {!IS_MUTED(_unit)} && {[_unit] call FUNC(canUnderstand)}) then {
                            private _channel = if (_route isNotEqualTo []) then {_route select 2} else {
                                [_recRadio] call EFUNC(api,getRadioChannel)
                            };
                            private _model = getText (configFile >> "CfgWeapons" >> _recRadio >> "displayName");
                            _talkers pushBackUnique format ["%1  CH %2   %3", _model, _channel, name _unit];
                        };
                        _speakingRadios pushBack _params;
                    };
                } forEach _hearableRadios;

                #ifdef ENABLE_PERFORMANCE_COUNTERS
                    END_COUNTER(hearableRadios);
                #endif
            };

            #ifdef ENABLE_PERFORMANCE_COUNTERS
                END_COUNTER(radio_loop_single_radio);
            #endif
        };
    } forEach _radios;

    #ifdef ENABLE_PERFORMANCE_COUNTERS
        if (_radios isNotEqualTo []) then {
            END_COUNTER(radio_loop);
        };

        BEGIN_COUNTER(updateSpeakingData_loop);
    #endif

    {
        private _unit = objectFromNetId _x;
        if (!isNull _unit) then {
            _sentMicRadios pushBack _unit;
            private _tsId = GET_TS3ID(_unit);
            _receiverIds pushBackUnique _tsId;
            private _params = HASH_GET(_compiledParams,_x);
            private _canUnderstand = [_unit] call FUNC(canUnderstand);
            private _paramArray = ["r", _tsId, !_canUnderstand, count _params];
            _paramArray append (flatten _params);
            ["updateSpeakingData", _paramArray] call EFUNC(sys_rpc,callRemoteProcedure);
        };
    } forEach HASH_KEYS(_compiledParams);

    #ifdef ENABLE_PERFORMANCE_COUNTERS
        END_COUNTER(updateSpeakingData_loop);

        END_COUNTER(speaking_loop_with_transmissions);
    #endif
};

// Send the final empty receiver list even when the transmission loop is skipped.
{
    ["updateSpeakingData", ["r", _x, 0, 0]] call EFUNC(sys_rpc,callRemoteProcedure);
} forEach ((missionNamespace getVariable [QGVAR(previousReceiverIds), []]) - _receiverIds);
GVAR(previousReceiverIds) = _receiverIds;

#ifdef ENABLE_PERFORMANCE_COUNTERS
    BEGIN_COUNTER(muting);
#endif

{
    private _unit = _x;
    if (!isNull _unit) then {
        if (!IS_MUTED(_unit) && {_unit != acre_player}) then {
            if (_unit call FUNC(inRange)) then {
                TRACE_1("Calling processDirectSpeaker",_unit);
                private _params = [_unit] call FUNC(processDirectSpeaker);
                ["updateSpeakingData", _params] call EFUNC(sys_rpc,callRemoteProcedure);
            } else {
                if !(_unit in _sentMicRadios) then {
                    ["updateSpeakingData", ["m", GET_TS3ID(_unit), 0]] call EFUNC(sys_rpc,callRemoteProcedure);
                };
            };
        } else {
            if (_unit != acre_player) then {
                ["updateSpeakingData", ['m', GET_TS3ID(_unit), 0]] call EFUNC(sys_rpc,callRemoteProcedure);
            };
        };
    };
} forEach GVAR(speakers);

{
    private _speakingId = _x;

    // Check speaking gods to only allow hearing by the god's target group
    if ((EGVAR(sys_godmode,speakingGods) find _speakingId) != -1) then {
        ["updateSpeakingData", ["g", _speakingId, 0, GVAR(godVolume)]] call EFUNC(sys_rpc,callRemoteProcedure);
    };
} forEach GVAR(godSpeakers);

if (ACRE_IS_SPECTATOR) then {
    // A mod that controls unconscious voice ([UM] ACE Medical Additions) mutes a downed player in its spectator through
    // ACE's acre_sys_core_isDisabled. Only then: plain ACE also sets it on knockout, and spectators stay audible there.
    private _voiceManaged = [] call FUNC(isUnconsciousVoiceManaged);
    {
        private _speakingId = _x;
        private _volume = GVAR(spectatorVolume);
        if (ACRE_MUTE_SPECTATORS || {
            _voiceManaged && {
                private _speaker = [_speakingId] call FUNC(ts3idToPlayer);
                !isNull _speaker && {_speaker getVariable ["acre_sys_core_isDisabled", false]}
            }
        }) then {
            _volume = 0;
        };
        ["updateSpeakingData", ["s", _speakingId, 0, _volume]] call EFUNC(sys_rpc,callRemoteProcedure);
    } forEach GVAR(spectatorSpeakers);
};

#ifdef ENABLE_PERFORMANCE_COUNTERS
    END_COUNTER(muting);

    if (GVAR(speaking_cache_valid)) then {
        END_COUNTER(speaking_loop);
    };
#endif

// Only a pass with transmissions refreshes the cache, a change while nobody transmits is kept for the next one
if (GVAR(keyedMicRadios) isNotEqualTo []) then {
    GVAR(speaking_cache_valid) = true;
};

// Use a plain text control. Player names never become markup.
disableSerialization;
private _ctrl = uiNamespace getVariable [QGVAR(talkerControl), controlNull];
if (!_showNames && {isNull _ctrl}) exitWith {};
if (_talkers isEqualTo []) then {
    if (!isNull _ctrl) then {ctrlDelete _ctrl};
} else {
    private _display = findDisplay 46;
    if (isNull _display) exitWith {};
    if (isNull _ctrl) then {
        _ctrl = _display ctrlCreate ["RscStructuredText", -1];
        uiNamespace setVariable [QGVAR(talkerControl), _ctrl];
        _ctrl ctrlSetBackgroundColor [0, 0, 0, 0.45];
    };
    private _width = 0.36 * safeZoneW;
    private _xPos = safeZoneX + 0.02 * safeZoneW + GVAR(talkerPosition) * (0.96 * safeZoneW - _width);
    _ctrl ctrlSetPosition [_xPos, safeZoneY + 0.25 * safeZoneH, _width, 0.05 * count _talkers];
    private _lines = [];
    {
        if (_forEachIndex > 0) then {_lines pushBack lineBreak};
        _lines pushBack _x;
    } forEach _talkers;
    _ctrl ctrlSetStructuredText composeText _lines;
    _ctrl ctrlCommit 0;
};
