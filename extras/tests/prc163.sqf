// AN/PRC-163 and multi-channel radio framework checks. Run as init.sqf of an empty, isolated test mission on a
// dedicated server with CBA and TRE: it changes TRE's globals and captures its outgoing extension messages.
// Every check logs "PRC163 PASS <name>" or "PRC163 FAIL <name>" to the RPT, then "PRC163 TEST DONE".
[] spawn {
    sleep 2;
    diag_log "PRC163 TEST START";
    // Dedicated servers have neither a local listener nor a TeamSpeak pipe.
    acre_player = objNull;
    ACRE_EXTERNALLY_USED_PERSONAL_RADIOS = [];
    ACRE_BLOCKED_TRANSMITTING_RADIOS = [];
    ACRE_SPECTATOR_RADIOS = [];
    ACRE_IS_SPECTATOR = false;
    ACRE_ACTIVE_PTTKEY = -2;
    ACRE_BROADCASTING_RADIOID = "";
    tre_sys_core_pttKeyDown = false;
    tre_sys_core_lowered = false;
    tre_sys_core_globalVolume = 1;
    ACRE_ACCESSIBLE_RACK_RADIOS = [];
    ACRE_HEARABLE_RACK_RADIOS = [];
    ACRE_ACTIVE_EXTERNAL_RADIOS = [];
    ACRE_EXTERNALLY_USED_MANPACK_RADIOS = [];
    ACRE_ARSENAL_RADIOS = [];
    ACRE_PTT_RELEASE_DELAY = 0.1;
    tre_sys_list_hintDisplays = [];
    tre_sys_list_hintBuffer = [[],[],[],[],[]];
    tre_sys_io_pipeCode = "1";
    tre_sys_io_outbox = [];
    private _failures = 0;
    private _check = {
        params ["_ok", "_name"];
        if (!_ok) then {_failures = _failures + 1};
        diag_log format ["PRC163 %1 %2", ["FAIL", "PASS"] select _ok, _name];
    };
    private _event = {[_this select 0, _this select 1, _this param [2, []]] call tre_sys_data_fnc_dataEvent};
    private _id = "ACRE_PRC163_ID_500";
    private _one = "ACRE_PRC152_ID_501";
    private _two = "ACRE_PRC152_ID_502";
    {
        tre_sys_data_radioData setVariable [_x, createLocation ["NameLocal", [0, 0, 0], 0, 0]];
        [_x, "initializeComponent", [getText (configFile >> "CfgWeapons" >> _x >> "acre_baseClass"), "default"]] call tre_sys_data_fnc_dataEvent;
    } forEach [_id, _one, _two];
    [_two, "setCurrentChannel", 1] call _event;

    // Fresh personal radio preferences must preserve the mission channel plan and focus.
    tre_sys_core_rememberRadio = true;
    private _prefs = ["tre_audio_ACRE_PRC163_0_setVolume", "tre_audio_ACRE_PRC163_1_setSpatial"];
    private _oldPrefs = _prefs apply {profileNamespace getVariable _x};
    profileNamespace setVariable [_prefs select 0, 0.7];
    profileNamespace setVariable [_prefs select 1, -1];
    [_id, "ACRE_PRC163"] call tre_sys_radio_fnc_restoreAudio;
    private _saved = [_id, "getState", "receivers"] call _event;
    diag_log format ["PRC163 restored receivers %1", _saved];
    [(_saved select 0 select 1) == 0.7 && {(_saved select 1 select 2) == -1} &&
        {([_id, "getState", "focus"] call _event) == 0}, "restore independent volume and ear without changing focus"] call _check;
    {profileNamespace setVariable [_x, _oldPrefs select _forEachIndex]} forEach _prefs;
    tre_sys_core_rememberRadio = false;

    // ---- data model
    private _receivers = [_id, "getState", "receivers"] call _event;
    [count _receivers == 2 && {(_receivers apply {_x select 0}) isEqualTo [0, 1]}, "two channels, M1 preset 1, M2 preset 2"] call _check;
    [count ([_id, "getState", "channels"] call _event) == 99, "99 presets"] call _check;
    private _freq152 = ([_two, "getCurrentChannelData"] call _event) getVariable "frequencyRX";
    private _freq163 = ([_id, "getChannelData", 1] call _event) getVariable "frequencyRX";
    [_freq152 == _freq163, "presets on the PRC-152 frequency plan"] call _check;

    // Panel controls belong to the channel in focus
    [_id, "setSpatial", -1] call _event;
    [_id, "setVolume", 0.5] call _event;
    [_id, "setStateCritical", ["focus", 1]] call _event;
    [_id, "setSpatial", 1] call _event;
    [_id, "setVolume", 1] call _event;
    [([_id, "getCurrentChannel"] call _event) == 1, "focus M2: current channel is M2's"] call _check;
    [_id, "setStateCritical", ["focus", 0]] call _event;
    _receivers = [_id, "getState", "receivers"] call _event;
    [(_receivers select 0) isEqualTo [0, 0.5, -1, 0, 0] && {(_receivers select 1) isEqualTo [1, 1, 1, 0, 1]}, "independent volume, ear and selector"] call _check;
    [abs (([_id, "getVolume"] call _event) - 0.125) < 1e-6 && {([_id, "getSpatial"] call _event) == -1}, "getVolume/getSpatial follow focus"] call _check;

    // ---- framework helpers
    [([_id] call tre_sys_radio_fnc_receiverCount) == 2 && {([_one] call tre_sys_radio_fnc_receiverCount) == 1}, "receiver count from config"] call _check;
    [([_id + "~1"] call tre_sys_core_fnc_decodeRadioId) isEqualTo [_id, 1], "decode transmit channel"] call _check;
    [([_one + "~1"] call tre_sys_core_fnc_decodeRadioId) isEqualTo [_one + "~1", -1], "single-channel radios never decode a channel"] call _check;
    [([_id + "~x"] call tre_sys_core_fnc_decodeRadioId) select 1 == -1 && {([_id + "~-1"] call tre_sys_core_fnc_decodeRadioId) select 1 == -1}, "reject junk channels"] call _check;
    [([_id] call tre_sys_core_fnc_encodeRadioId) == _id, "plain ID while not keyed"] call _check;
    [count ([_id] call tre_sys_radio_fnc_getReceiveChannelData) == 2 && {count ([_one] call tre_sys_radio_fnc_getReceiveChannelData) == 1}, "receive channel data per receiver"] call _check;
    private _available = [[_one, _two], [_id], false] call tre_sys_modes_fnc_checkAvailability;
    [_available isEqualTo [[_one, [_id]], [_two, [_id]]], "both nets available"] call _check;

    // Idle jammer audio uses the receiver's own gain, ear and squelch even without focus.
    private _channels = [_id, "getState", "channels"] call _event;
    private _first = _channels select 0;
    private _second = _channels select 1;
    private _freq1 = _first getVariable "frequencyRX";
    _second setVariable ["squelch", 7];
    private _idle = [_id] call tre_sys_jamming_fnc_getIdleReceivers;
    [_idle isEqualTo [[_id + "#rx0", _freq1, -113, 0.125, -1], [_id + "#rx1", _freq163, -109, 1, 1]], "independent idle jammer routes"] call _check;
    _second setVariable ["squelch", 3];
    _first setVariable ["encryption", 1];
    [(([_id] call tre_sys_jamming_fnc_getIdleReceivers) apply {_x select 0}) isEqualTo [_id + "#rx1"], "encrypted M1 leaves analog M2 noise"] call _check;
    _first setVariable ["encryption", 0];
    [(([_one] call tre_sys_jamming_fnc_getIdleReceivers) apply {_x select 0}) isEqualTo [_one], "single receiver keeps its noise ID"] call _check;

    // Seed two fresh propagation results. Keep the active jammer snapshot in the same frame.
    private _antenna = "Land_HelipadEmpty_F" createVehicleLocal [0, 0, 0];
    private _savedEnabled = tre_sys_jamming_enabled;
    isNil {
        tre_sys_jamming_enabled = true;
        tre_sys_jamming_activeFrame = diag_frameNo;
        tre_sys_jamming_active = [["test", [], []]];
        {
            _x params ["_frequency", "_level"];
            private _key = format ["%1_f%2", _id, _frequency toFixed 6];
            tre_sys_jamming_jamCache set [_key, [_frequency, _level, diag_tickTime, getPosASL _antenna,
                tre_sys_jamming_version, 0, 0, 0, _antenna, getPosASL _antenna]];
        } forEach [[_freq1, -82], [_freq163, -101]];
        private _levels = [_freq1, _freq163, _freq1] apply {[_id, _x] call tre_sys_jamming_fnc_getJamming};
        [_levels isEqualTo [-82, -101, -82], "alternating jammer frequencies keep separate levels"] call _check;
        tre_sys_jamming_activeFrame = -1;
        tre_sys_jamming_enabled = _savedEnabled;
        {tre_sys_jamming_jamCache deleteAt format ["%1_f%2", _id, _x toFixed 6]} forEach [_freq1, _freq163];
    };
    deleteVehicle _antenna;

    // ---- dual reception
    tre_sys_core_fullDuplex = false;
    tre_sys_core_interference = true;
    private _sources = [[objNull, _one, [1, -65], []], [objNull, _two, [1, -65], []]];
    private _heard = [_id, "handleMultipleTransmissions", _sources] call tre_sys_data_fnc_transEvent;
    diag_log format ["PRC163 routes %1", _heard apply {_x select 4}];
    [(_heard apply {_x select 1}) isEqualTo [_one, _two], "dual receive"] call _check;
    [(_heard apply {_x select 4}) isEqualTo [[0.125, -1, "M1 01"], [1, 1, "M2 02"]], "per-channel volume, ear and label"] call _check;
    [(_sources select 0) isEqualTo [objNull, _one, [1, -65], []], "transmissions not modified"] call _check;
    [([_id] call tre_sys_jamming_fnc_getIdleReceivers) isEqualTo [], "busy receivers suppress idle jammer noise"] call _check;
    [_id, "handleEndTransmission", [_one]] call tre_sys_data_fnc_transEvent;
    [([_id + "#rx1", "rxHeard", []] call tre_sys_data_fnc_getScratchData) isEqualTo [_two], "other channel still open"] call _check;
    [(([_id] call tre_sys_jamming_fnc_getIdleReceivers) apply {_x select 0}) isEqualTo [_id + "#rx0"], "M1 idle while M2 receives"] call _check;
    [_id, "handleEndTransmission", [_two]] call tre_sys_data_fnc_transEvent;

    // Both channels on the same net play it once, on the channel in focus
    _receivers = +([_id, "getState", "receivers"] call _event);
    (_receivers select 1) set [0, 0];
    [_id, "setStateCritical", ["receivers", _receivers]] call _event;
    _heard = [_id, "handleMultipleTransmissions", [_sources select 0]] call tre_sys_data_fnc_transEvent;
    [count _heard == 1 && {((_heard select 0) select 4) select 2 == "M1 01"}, "same preset played once"] call _check;
    (_receivers select 1) set [0, 1];
    [_id, "setStateCritical", ["receivers", _receivers]] call _event;

    // Same frequency, different receive settings. Only M2 can decode or open its squelch.
    [_id, "handleEndTransmission", [_one]] call tre_sys_data_fnc_transEvent;
    _second setVariable ["frequencyRX", _freq1];
    {
        _x params ["_field", "_value"];
        private _original = _first getVariable _field;
        _first setVariable [_field, _value];
        _heard = [_id, "handleMultipleTransmissions", [_sources select 0]] call tre_sys_data_fnc_transEvent;
        [(_heard apply {(_x select 4) select 2}) isEqualTo ["M2 02"], "M2 fallback for " + _field] call _check;
        [_id, "handleEndTransmission", [_one]] call tre_sys_data_fnc_transEvent;
        _first setVariable [_field, _original];
    } forEach [["CTCSSRx", 88.5], ["modulation", "AM"], ["encryption", 1], ["squelch", 60]];
    _second setVariable ["frequencyRX", _freq163];

    // ---- transmission
    {
        private _ok = [_id, "handlePTTDown", [_x]] call tre_sys_data_fnc_transEvent;
        private _txChannel = [_id, "getTransmitChannel"] call _event;
        private _txFreq = ([_id, "getCurrentChannelData"] call _event) getVariable "frequencyTX";
        private _expected = ([_id, "getChannelData", _x] call _event) getVariable "frequencyTX";
        [_ok && {_txChannel == _x} && {_txFreq == _expected}, format ["PTT channel %1", _x + 1]] call _check;
        [([_id] call tre_sys_core_fnc_encodeRadioId) == format ["%1~%2", _id, _x], format ["voice ID carries channel %1", _x + 1]] call _check;
        [_id, "handlePTTUp"] call tre_sys_data_fnc_transEvent;
    } forEach [0, 1];
    [([_id, "getTransmitChannel"] call _event) == -1, "not keyed after release"] call _check;
    // A remote 163 transmitting on M2 only reaches M2's net
    [_id, "remoteTxChannel", 1] call tre_sys_data_fnc_setScratchData;
    [[_id, _two] call tre_sys_modes_fnc_sc_muting && {!([_id, _one] call tre_sys_modes_fnc_sc_muting)}, "remote M2 reaches only preset 2"] call _check;
    [_id, "remoteTxChannel", -1] call tre_sys_data_fnc_setScratchData;
    [([_id, "getCurrentChannel"] call _event) == 0, "focus unchanged"] call _check;

    // Multi-channel PTT keys
    ACRE_ACTIVE_RADIO = _id;
    private _payload = format ["startRadioSpeaking:%1~1,1,", _id];
    [-4] call tre_sys_core_fnc_handleMultiPttKeyPress;
    [_payload in tre_sys_io_outbox, "channel 2 key: start message with channel and M2's ear"] call _check;
    [-3] call tre_sys_core_fnc_handleMultiPttKeyPress;
    [-3] call tre_sys_core_fnc_handleMultiPttKeyPressUp;
    [ACRE_ACTIVE_PTTKEY == -4, "overlapping key ignored"] call _check;
    [-4] call tre_sys_core_fnc_handleMultiPttKeyPressUp;
    [ACRE_ACTIVE_PTTKEY == -2, "owner released"] call _check;
    [tre_sys_io_outbox findIf {_x find "playLoadedSound:Acre_GenericBeep,2,0,0," == 0} >= 0, "beep in M2's ear"] call _check;
    sleep 0.5;
    ["stopRadioSpeaking:," in tre_sys_io_outbox, "stop message"] call _check;
    ACRE_BROADCASTING_RADIOID = "";
    [-3] call tre_sys_core_fnc_handleMultiPttKeyPress;
    [(format ["startRadioSpeaking:%1~0,-1,", _id]) in tre_sys_io_outbox, "channel 1 key: start message"] call _check;
    [-3] call tre_sys_core_fnc_handleMultiPttKeyPressUp;
    sleep 0.5;
    ACRE_BROADCASTING_RADIOID = "";
    ACRE_ACTIVE_RADIO = _one;
    [-4] call tre_sys_core_fnc_handleMultiPttKeyPress;
    [ACRE_ACTIVE_PTTKEY == -2, "channel 2 key ignored on a single-channel radio"] call _check;
    [-3] call tre_sys_core_fnc_handleMultiPttKeyPress;
    [tre_sys_io_outbox findIf {_x find (format ["startRadioSpeaking:%1,", _one]) == 0} >= 0, "channel 1 key keys a single-channel radio"] call _check;
    [-3] call tre_sys_core_fnc_handleMultiPttKeyPressUp;
    sleep 0.5;
    ACRE_BROADCASTING_RADIOID = "";

    // ---- band limits
    tre_sys_prc163_bandLimits = true;
    private _rx = [_id] call tre_sys_radio_fnc_getReceiveChannelData;
    [(([_id] call tre_sys_jamming_fnc_getIdleReceivers) apply {_x select 0}) isEqualTo [_id + "#rx0"], "out-of-band M2 has no noise"] call _check;
    [count _rx == 1, "band limits: M2 cannot receive a VHF preset"] call _check;
    [!([_id, "handlePTTDown", [1]] call tre_sys_data_fnc_transEvent), "band limits: M2 cannot transmit on VHF"] call _check;
    [[_id, "handlePTTDown", [0]] call tre_sys_data_fnc_transEvent, "band limits: M1 transmits on VHF"] call _check;
    [_id, "handlePTTUp"] call tre_sys_data_fnc_transEvent;
    tre_sys_prc163_bandLimits = false;

    // ---- config-driven framework
    ["ACRE_PRC163" call tre_sys_gestures_fnc_isHeadsetRadio && {!("ACRE_PRC343" call tre_sys_gestures_fnc_isHeadsetRadio)} && {"ACRE_PRC152" call tre_sys_gestures_fnc_isHeadsetRadio}, "gesture from config"] call _check;
    [([_id, "name"] call tre_api_fnc_mapChannelFieldName) == "description" && {(["ACRE_PRC148_ID_1", "description"] call tre_api_fnc_mapChannelFieldName) == "label"}, "channel name field from config"] call _check;
    [[_id, true] call tre_api_fnc_setRadioSpeaker, "speaker on"] call _check;
    [([_id] call tre_api_fnc_isRadioSpeaker) && {[_id, "isExternalAudio"] call _event}, "speaker from config"] call _check;
    [_id, false] call tre_api_fnc_setRadioSpeaker;
    [!([_id] call tre_api_fnc_isRadioSpeaker) && {!([_id, "SIDEAUDIO"] call tre_api_fnc_setRadioAudioSource)}, "audio sources from config"] call _check;
    ACRE_ACTIVE_RADIO = _id;
    [-1] call tre_sys_core_fnc_switchChannelFast;
    [([_id] call tre_api_fnc_getRadioChannel) == 99, "fast channel switch wraps at 99"] call _check;
    [1] call tre_sys_core_fnc_switchChannelFast;
    [([_id] call tre_api_fnc_getRadioChannel) == 1, "fast channel switch wraps to 1"] call _check;
    [([_one] call tre_api_fnc_getRadioChannel) == 1, "PRC-152 untouched"] call _check;
    [getText (configFile >> "CfgVehicles" >> "ACRE_RadioSupplyCrate" >> "TransportItems" >> "_xx_ACRE_PRC163" >> "name") == "ACRE_PRC163", "in the radio supply crate"] call _check;
    [getNumber (configFile >> "CfgVehicles" >> "ACRE_RadioSupplyCrate" >> "TransportItems" >> "_xx_ACRE_PRC152" >> "count") == 10, "crate keeps the other radios"] call _check;

    // Panel input uses the same dispatch as the mouse handler.
    private _press = {
        {[_id, _x] call tre_sys_prc163_fnc_panelKey} forEach _this;
    };
    private _read = {([_id, "getChannelData", 11] call _event) getVariable _this};
    [] call tre_sys_prc163_fnc_resetPanel;
    ["ENT", "1", "2", "ENT"] call _press;
    [([_id, "getCurrentChannel"] call _event) == 11, "ENT opens GO TO PRESET"] call _check;
    ["2"] call _press;
    private _light = [_id, "getState", "panelLight"] call _event;
    ["2", "2"] call _press;
    [_light == 0 && {([_id, "getState", "panelLight"] call _event) == 2}, "LT cycles the backlight in the radio's data"] call _check;
    private _offset = round (getNumber (configFile >> "CfgWorlds" >> worldName >> "longitude") / 15);
    [([false] call tre_sys_prc163_fnc_clock) == ([dayTime, "HH:MM:SS"] call BIS_fnc_timeToString) &&
        {([true] call tre_sys_prc163_fnc_clock) == ([((dayTime - _offset) mod 24 + 24) mod 24, "HH:MM:SS"] call BIS_fnc_timeToString)},
        "clock shows mission time, UTC from the map's longitude"] call _check;
    ["3", "4"] call _press;
    [("encryption" call _read) == 1 && {("squelch" call _read) == 0}, "MODE and SQL"] call _check;
    ["4", "8", "1", "2", "ENT", "ENT", "1", "2", "ENT"] call _press;
    [("description" call _read) == "AD" && {"AD" in ([_id, "getListInfo"] call _event)}, "PGM name reaches radio list"] call _check;
    ["ENT", "1", "1", "2", "ENT"] call _press;
    [("description" call _read) == "BD", "multi-tap cycles then advances"] call _check;
    ["9", "ENT", "9", "0", "ENT"] call _press;
    [tre_sys_prc163_error != "" && {("frequencyRX" call _read) != 90}, "PGM rejects band gap"] call _check;
    ["CLR", "2", "3", "0", "+", "5", "ENT", "9", "ENT", "-", "ENT"] call _press;
    private _packet = [11, [_id, "getChannelData", 11] call _event] call tre_sys_data_fnc_serialize;
    private _remoteData = (_packet call tre_sys_data_fnc_deserialize) select 1;
    [(_remoteData getVariable "frequencyRX") == 230.5 && {(_remoteData getVariable "frequencyTX") == 230.5}, "PGM RX and USE RX survive MP serialization"] call _check;
    ["9", "9", "9", "ENT", "4", "2", "ENT", "LEFT", "LEFT", "5", "ENT"] call _press;
    [([_id, "getState", "zeroized"] call _event) && {("TEK" call _read) == 42 && {("encryption" call _read) == 1}}, "ZERO keeps the stored key"] call _check;
    private _rxData = ([_id] call tre_sys_radio_fnc_getReceiveChannelData) select 0;
    [(([_id, "getCurrentChannelData"] call _event) getVariable "TEK") == -1 && {(_rxData getVariable "TEK") == -2},
        "ZERO leaves CT with no usable key"] call _check;
    ["7", "9", "ENT", "+", "ENT", "LEFT"] call _press;
    [("power" call _read) == 250, "OPT TX POWER"] call _check;
    [_id, "setSpatial", 0] call _event;
    ["7", "ENT", "ENT", "+", "ENT", "9", "ENT", "+", "ENT", "LEFT", "LEFT"] call _press;
    [([_id, "getSpatial"] call _event) == -1 && {[_id, "isExternalAudio"] call _event}, "OPT ear and speaker"] call _check;
    ["7", "9", "9", "9", "ENT", "+", "ENT", "3", "RIGHT"] call _press;
    [("encryption" call _read) == 1 && {([_id, "getState", "focus"] call _event) == 1}, "lock keeps softkeys active"] call _check;
    ["LEFT", "CLR", "ENT", "3"] call _press;
    [("encryption" call _read) == 0, "CLR ENT unlocks"] call _check;
    tre_sys_prc163_bandLimits = true;
    [!([1, 60] call tre_sys_prc163_fnc_validFrequency) && {[1, 450] call tre_sys_prc163_fnc_validFrequency}, "M2 programming limits"] call _check;
    tre_sys_prc163_bandLimits = false;
    [([30,88,118,174,225,512] findIf {!([0, _x] call tre_sys_prc163_fnc_validFrequency)}) == -1 &&
        {([29,89,175,513] findIf {[0, _x] call tre_sys_prc163_fnc_validFrequency}) == -1}, "programming endpoints and gaps"] call _check;

    ["8", "1", "2", "ENT", "6", "ENT", "+", "ENT", "LEFT", "LEFT"] call _press;
    [("power" call _read) == 1000, "PGM power wraps list and saves"] call _check;

    // ---- power
    [_id, "setOnOffState", 0] call _event;
    [([[_one, _two], [_id], false] call tre_sys_modes_fnc_checkAvailability) isEqualTo [[_one, []], [_two, []]], "power off silences both"] call _check;
    [[_id, "getState", "zeroized"] call _event, "ZERO survives power off"] call _check;
    [_id, "setOnOffState", 1] call _event;
    ["8", "1", "2", "ENT", "9", "9", "9", "9", "9", "ENT", "4", "2", "ENT", "LEFT", "LEFT"] call _press;
    [!([_id, "getState", "zeroized"] call _event) && {("TEK" call _read) == 42 &&
        {(([_id, "getCurrentChannelData"] call _event) getVariable "TEK") == 42}}, "PGM KEY loads the key again after ZERO"] call _check;
    [_id, "setOnOffState", 0] call _event;
    // Isolated server only. Simulate ACE's setHearingCapability input and check both audio paths.
    tre_sys_core_lowered = false;
    tre_sys_core_ignoreEarplugs = true;
    [0.5] call tre_api_fnc_setGlobalVolume;
    [([1] call tre_sys_core_fnc_headsetVolume) == 0.5, "no ACE fallback"] call _check;
    ACE_player = objNull;
    ace_hearing_volume = 1;
    ace_hearing_volumeAttenuation = 0.2;
    ace_hearing_unconsciousnessVolume = 0.05;
    ace_common_setHearingCapabilityMap = createHashMapFromArray [["ace_hearing", 0.2], ["ace_hearing_ehp", 0.1]];
    private _gain = 0.1 ^ 0.33;
    [_gain] call tre_api_fnc_setGlobalVolume;
    [tre_sys_core_globalVolume == _gain && {([1] call tre_sys_core_fnc_headsetVolume) == 1}, "earplugs and EHP bypass only on headset"] call _check;
    tre_sys_core_lowered = true;
    [([1] call tre_sys_core_fnc_headsetVolume) < _gain, "lowered headset uses protected volume"] call _check;
    tre_sys_core_lowered = false;
    tre_sys_core_ignoreEarplugs = false;
    [([1] call tre_sys_core_fnc_headsetVolume) == _gain, "earplug opt out"] call _check;
    tre_sys_core_ignoreEarplugs = true;
    ace_hearing_volume = 0.6;
    [_gain] call tre_api_fnc_setGlobalVolume;
    [tre_sys_core_headsetGain == (0.6 ^ 0.33), "hearing damage retained"] call _check;
    ace_common_setHearingCapabilityMap set ["mission", 0.4];
    [_gain] call tre_api_fnc_setGlobalVolume;
    [tre_sys_core_headsetGain == (0.4 ^ 0.33), "mission attenuation retained"] call _check;
    ace_hearing_disableVolumeUpdate = true;
    [_gain] call tre_api_fnc_setGlobalVolume;
    [tre_sys_core_headsetGain == _gain, "disabled ACE updates fallback"] call _check;
    tre_sys_io_pipeCode = "0";
    diag_log format ["PRC163 TEST DONE (%1 failed)", _failures];
};
