#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Handles the event of other (remote) players starting to speaking.
 *
 * Arguments:
 * 0: TeamSpeak ID of talking player <STRING>
 * 1: Language ID <STRING>
 * 2: Net ID of player object <STRING>
 * 3: Speaking Type <STRING>
 * 4: Radio ID (default: ',') <STRING>
 *
 * Return Value:
 * Handled <BOOL>
 *
 * Example:
 * [] call tre_sys_core_fnc_remoteStartSpeaking
 *
 * Public: No
 */

ACRE_COUNTERS = [];
CREATE_COUNTER(speaking_loop);
CREATE_COUNTER(speaking_loop_with_transmissions);
CREATE_COUNTER(signal_code);
CREATE_COUNTER(radio_loop);
CREATE_COUNTER(muting);
CREATE_COUNTER(updateSpeakingData_loop);
CREATE_COUNTER(handleMultipleTransmissions);
CREATE_COUNTER(data_events);
CREATE_COUNTER(radio_loop_single_radio);
CREATE_COUNTER(hearableRadios);
// PREP(processRadioSpeaker);

TRACE_1("START SPEAKING ENTER",_this);
params ["_speakingId","_languageId","_netId","_speakingType",["_radioId",","]];

if (!(_speakingId isEqualType 0)) then { _speakingId = parseNumber _speakingId; };
if (!(_languageId isEqualType 0)) then { _languageId = parseNumber _languageId; };
if (!(_speakingType isEqualType 0)) then { _speakingType = parseNumber _speakingType; };


private _result = false;
//if (_speakingType != 1 || {_radioId != ACRE_BROADCASTING_RADIOID}) then {
    private _unit = objectFromNetId _netId; // will be objNull if not found.

    //Ensure unit wasn't previously speaking
    REM(GVAR(speakers),_unit);
    REM(GVAR(spectatorSpeakers),_speakingId);
    REM(GVAR(godSpeakers),_speakingId);
    REM(GVAR(keyedMicRadios),_unit);
    _unit setVariable [QGVAR(pendingStart), nil];
    GVAR(pendingUnits) deleteAt _speakingId;

    //Ensure the incoming ID is solid.
    private _found = false;
    {
        _x params ["_remoteTs3Id","_remoteUser"];
        if (_remoteTs3Id == _speakingId) exitWith {
            _found = true;
            if (_unit != _remoteUser) then {
                GVAR(playerList) set [_forEachIndex, [_speakingId, _unit]];
                REM(GVAR(speakers),_remoteUser);
                REM(GVAR(spectatorSpeakers),_remoteTs3Id);
                REM(GVAR(godSpeakers),_remoteTs3Id);
                REM(GVAR(keyedMicRadios),_remoteUser);
                /*if (_remoteTs3Id in ACRE_SPECTATORS_LIST) then {
                    GVAR(spectatorSpeakers) pushBackUnique _remoteTs3Id;
                };*/
            };
            // Case where objects dont match but we found our TS ID.
        };
    } forEach (GVAR(playerList));
    if (!_found) then {
        GVAR(playerList) pushBack [_speakingId,_unit];
    };

    if (_speakingId in ACRE_SPECTATORS_LIST) exitWith {
        GVAR(spectatorSpeakers) pushBack _speakingId;
        false;
    };

    if (isNull _unit) exitWith {
        WARNING_4("START SPEAKING: acre_player [%1] could not find a player with ID: %2 %3 - Speaking Type: %4",acre_player,_speakingId,_netId,_speakingType);
        // The voice app can be faster than Arma, for example while we are still loading. Start them as soon as their
        // unit is here, unless they stop speaking (or start again) before that.
        GVAR(pendingStartCount) = GVAR(pendingStartCount) + 1;
        GVAR(pendingUnits) set [_speakingId, GVAR(pendingStartCount)];
        [{
            params ["_args", "_speakingId", "_token"];
            (GVAR(pendingUnits) getOrDefault [_speakingId, -1]) != _token || {!isNull objectFromNetId (_args select 2)}
        }, {
            params ["_args", "_speakingId", "_token"];
            if ((GVAR(pendingUnits) getOrDefault [_speakingId, -1]) == _token) then {
                _args call FUNC(remoteStartSpeaking);
            };
        }, [+_this, _speakingId, GVAR(pendingStartCount)]] call CBA_fnc_waitUntilAndExecute;
        false
    };

    _unit setVariable [QGVAR(ts3id), _speakingId];
    _unit setVariable [QGVAR(languageId), _languageId];
    TRACE_1("unit pos",getPosASL _unit);
    private _isMuted = IS_MUTED(_unit);
    _unit setRandomLip true;

    // A multi-channel radio sends the channel it transmits on with its ID (fnc_encodeRadioId)
    private _txChannel = -1;
    if (_speakingType == SPEAKING_TYPE_RADIO) then {
        ([_radioId] call FUNC(decodeRadioId)) params ["_plainId", "_channel"];
        _radioId = _plainId;
        _txChannel = _channel;
    };
    ["acre_remoteStartedSpeaking", [_unit, _speakingType, _radioId]] call CBA_fnc_localEvent; // [unit, speaking type, radio ID]

    if (!_isMuted) then {
        TRACE_3("REMOTE STARTED SPEAKING",_speakingId,_speakingType,(_unit distance acre_player));
        _unit setVariable [QGVAR(lastSpeakingEventTime), diag_tickTime, false];
        if (_speakingType == SPEAKING_TYPE_RADIO) then { // Radio
            if ([_radioId] call EFUNC(sys_radio,radioExists)) then {
                // Read by a multi-channel radio's getCurrentChannelData; -1 for plain radio IDs
                SCRATCH_SET(_radioId,"remoteTxChannel",_txChannel);
                // Handle rack radios or shared manpack radios that are simultaneously in use. The own transmission must not
                // block the next press of push-to-talk.
                if (_unit != acre_player && {
                    _radioId in ACRE_ACCESSIBLE_RACK_RADIOS || {_radioId in ACRE_HEARABLE_RACK_RADIOS} || {_radioId in ACRE_EXTERNALLY_USED_MANPACK_RADIOS} || {_radioId in ACRE_ACTIVE_EXTERNAL_RADIOS}
                }) then {
                    ACRE_BLOCKED_TRANSMITTING_RADIOS pushBackUnique _radioId;
                };

                GVAR(speakers) pushBack _unit;
                private _val = [_netId, _speakingId];
                HASH_SET(GVAR(keyedRadioIds),_radioId,_val);
                _unit setVariable [QGVAR(currentSpeakingRadio), _radioId];
                private _speakerRadio = [];
                private _nearRadios = [ACRE_LISTENER_POS, NEAR_RADIO_RANGE] call EFUNC(sys_radio,nearRadios);
                if (EGVAR(sys_zeus,zeusCommunicateViaCamera) && {call FUNC(inZeus)}) then {
                    _nearRadios append ([getPosASL curatorCamera, NEAR_RADIO_RANGE] call EFUNC(sys_radio,nearRadios));
                    _nearRadios = _nearRadios arrayIntersect _nearRadios;
                };
                {
                    if ([_x, "isExternalAudio"] call EFUNC(sys_data,dataEvent)) then {
                        _speakerRadio pushBack _x;
                    };
                } forEach _nearRadios;
                if (_speakerRadio isNotEqualTo GVAR(nearRadios)) then {
                    GVAR(speaking_cache_valid) = false; // loudspeakers around the listener changed: every talker can be heard differently
                };
                GVAR(nearRadios) = _speakerRadio;
                private _personalRadioList = [] call EFUNC(sys_data,getPlayerRadioList);
                if (_radioId in _personalRadioList && {ACRE_BROADCASTING_RADIOID == ""}) then {
                    ACRE_BROADCASTING_RADIOID = _radioId;
                    // diag_log text format["ASSIGNED ACRE_BROADCASTING_RADIOID REMOTE START: %1", ACRE_BROADCASTING_RADIOID];
                };
                private _okRadios = [[_radioId], _personalRadioList + GVAR(nearRadios), false] call EFUNC(sys_modes,checkAvailability);
                _okRadios = (_okRadios select 0) select 1;

                //_okRadios = _okRadios - [ACRE_BROADCASTING_RADIOID];
                if (_okRadios isNotEqualTo []) then {
                    missionNamespace setVariable [_radioId + "_signal_startTime", diag_tickTime];
                    _result = true;
                    _unit setVariable [QGVAR(speakingCacheDirty), true]; // refresh this talker only, the others are unchanged
                    GVAR(keyedMicRadios) pushBack _unit;
                    {
                        [_x, "handleBeginTransmission", [_radioId]] call EFUNC(sys_data,transEvent);
                    } forEach _okRadios;
                    if (ACRE_CORE_INIT) then { // Must wait for the map to have finished loading.
                        [_unit, _okRadios] call FUNC(processRadioSpeaker); // Call here to initiate the extension call.
                    };
                };

            } else {
                WARNING_1("Got start speaking event with non-existent radio id: %1",_radioId);
            };
        } else {
            if (_speakingType == SPEAKING_TYPE_GOD) then { // God Mode
                GVAR(godSpeakers) pushBack _speakingId;
            } else { // Direct / Intercom / Spectate / Zeus / Unknown
                if (_unit call FUNC(inRange)) then {
                    GVAR(speakers) pushBack _unit;
                } else {
                    // Out of range for now: hear them as soon as they come into range while they still speak. The voice
                    // app also tells us sooner than Arma that a Zeus speaks, and from which camera position.
                    GVAR(pendingStartCount) = GVAR(pendingStartCount) + 1;
                    _unit setVariable [QGVAR(pendingStart), GVAR(pendingStartCount)];
                    [{
                        params ["_unit", "_token"];
                        (_unit getVariable [QGVAR(pendingStart), -1]) != _token || {_unit call FUNC(inRange)}
                    }, {
                        params ["_unit", "_token"];
                        if ((_unit getVariable [QGVAR(pendingStart), -1]) == _token) then {
                            _unit setVariable [QGVAR(pendingStart), nil];
                            GVAR(speakers) pushBackUnique _unit;
                        };
                    }, [_unit, GVAR(pendingStartCount)]] call CBA_fnc_waitUntilAndExecute;
                };
            };
            TRACE_1("REMOVING FROM RADIO MICS LIST",GVAR(keyedMicRadios));
            REM(GVAR(keyedMicRadios),_unit);
            HASH_REM(GVAR(keyedRadioIds),_radioId);
        };
    } else {
        TRACE_3("MUTED:",_unit,_isMuted,_netId);
        // A player who just woke up unmutes on their own machine first: their start of speaking can come in
        // through TeamSpeak before Arma tells us they are awake. Start them as soon as we see them awake,
        // unless they stop speaking (or start again) before that.
        if (alive _unit) then {
            GVAR(pendingStartCount) = GVAR(pendingStartCount) + 1;
            _unit setVariable [QGVAR(pendingStart), GVAR(pendingStartCount)];
            [{
                params ["_unit", "_token"];
                (_unit getVariable [QGVAR(pendingStart), -1]) != _token || {!IS_MUTED(_unit)}
            }, {
                params ["_unit", "_token", "_args"];
                if ((_unit getVariable [QGVAR(pendingStart), -1]) == _token) then {
                    _unit setVariable [QGVAR(pendingStart), nil];
                    _args call FUNC(remoteStartSpeaking);
                };
            }, [_unit, GVAR(pendingStartCount), +_this], PENDING_START_TIMEOUT, {
                params ["_unit", "_token"];
                if ((_unit getVariable [QGVAR(pendingStart), -1]) == _token) then {
                    _unit setVariable [QGVAR(pendingStart), nil];
                };
            }] call CBA_fnc_waitUntilAndExecute;
        };
    };



_result
