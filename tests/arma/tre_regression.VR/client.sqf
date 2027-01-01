// The checks that need a player. Started by init.sqf, uses its TT_ functions.
TT_active = { toLower (missionNamespace getVariable ["ACRE_ACTIVE_RADIO", "<nil>"]) };
TT_idsOf = {
    params ["_base"];
    ([player] call tre_sys_core_fnc_getGear) select {(_x find (toLower _base + "_id_")) == 0}
};
TT_give = {
    params ["_base", ["_timeout", 20]];
    TT_giveBase = _base;
    TT_giveCount = count ([_base] call TT_idsOf) + 1;
    player addItemToBackpack _base;
    if !([{count ([TT_giveBase] call TT_idsOf) >= TT_giveCount}, _timeout] call TT_wait) exitWith {"<no ID>"};
    sleep 1; // a few passes of the radio monitor
    ([_base] call TT_idsOf) select -1
};
// Entries of the threaded call list that still wait for an answer (an array before #147)
TT_pendingCalls = {
    if (tre_sys_core_threadedExtCalls isEqualType []) exitWith { {!isNil "_x"} count tre_sys_core_threadedExtCalls };
    count tre_sys_core_threadedExtCalls
};

waitUntil { sleep 0.5; !isNull player && {missionNamespace getVariable ["ACRE_DATA_SYNCED", false]} && {time > 1} };
private _ready = [{missionNamespace getVariable ["ACRE_CORE_INIT", false]}, 120] call TT_wait;
["client starts with TeamSpeak connected", _ready, true] call TT_check;

// ---- Extension calls
TT_antennas = nil;
[{["antenna_status", [], true, {TT_antennas = _this}, "argument"] call tre_sys_core_fnc_callExt}] call TT_run;
["#139 threaded call answers", [{!isNil "TT_antennas"}] call TT_wait, true] call TT_check;
["#139 callback gets its argument and the failed antennas", missionNamespace getVariable ["TT_antennas", []], ["argument", []]] call TT_check;
["#147 answered calls are forgotten", [{(call TT_pendingCalls) == 0}, 5] call TT_wait, true] call TT_check;
["#139 array reply", ([{["signal_map_progress", ""] call tre_sys_core_fnc_callExt}] call TT_run) isEqualTypeArray [0, 0], true] call TT_check;
["#139 number reply", [{["no_such_command", [1, 2]] call tre_sys_core_fnc_callExt}] call TT_run, -1] call TT_check;

// #150: names over the real plugin (the stand-in for TeamSpeak has the channel "Lobby"), then letters it could contain
[{[] call tre_sys_core_fnc_updateVOIPInfo}] call TT_run;
["#150 channel name from TeamSpeak", [{(call tre_api_fnc_getVOIPChannelName) == "Lobby"}, 5] call TT_wait, true] call TT_check;
private _name = toString [65, 44, 32, 369, 1054, 55357, 56571];
[{["65 44 32 369 1054 55357 56571"] call tre_sys_core_fnc_handleGetVOIPChannelName}] call TT_run;
["#150 comma and unusual letters in a channel name", toArray (call tre_api_fnc_getVOIPChannelName), toArray _name] call TT_check;
[{["65 44 32 369 1054 55357 56571"] call tre_sys_core_fnc_handleGetVOIPServerName}] call TT_run;
["#150 comma and unusual letters in a server name", toArray (call tre_api_fnc_getVOIPServerName), toArray _name] call TT_check;

// ---- Radios in the inventory
removeAllItems player;
removeBackpack player;
player addBackpack "B_Carryall_mcamo";
sleep 1.5;
["#138 no radio, none active", call TT_active, ""] call TT_check;
private _a = ["ACRE_PRC343"] call TT_give;
["#138 first radio becomes active", call TT_active, _a] call TT_check;
private _b = ["ACRE_PRC152"] call TT_give;
[_b] call tre_api_fnc_setCurrentRadio;
private _c = ["ACRE_PRC148"] call TT_give;
["#138 picking up a radio keeps the active one", call TT_active, _b] call TT_check;
player removeItem _a;
sleep 1.5;
["#138 losing another radio keeps the active one", call TT_active, _b] call TT_check;

tre_sys_radio_newIdRequestTime = diag_tickTime;
tre_sys_radio_requestingNewId = true;
sleep 1.5;
["#138 the inventory is read while an ID is on its way", count tre_sys_radio_oldUniqueItemList, 2] call TT_check;
["#138 the active radio too", call TT_active, _b] call TT_check;
tre_sys_radio_newIdRequestTime = diag_tickTime - 60;
["#146 a lost answer does not stop later radios", (["ACRE_PRC343", 5] call TT_give) find "acre_prc343_id_", 0] call TT_check;
tre_sys_radio_requestingNewId = false;
sleep 2;

// All PRC-77 IDs taken
[[], {
    private _ids = [];
    for "_i" from 1 to 512 do {_ids pushBack _i};
    (tre_sys_server_radioIdMap select 0) pushBack "acre_prc77";
    (tre_sys_server_radioIdMap select 1) pushBack _ids;
}] remoteExec ["call", 2];
sleep 1;
player addItemToBackpack "ACRE_PRC77";
sleep 3;
["#146 the server tells that no ID is left", "acre_prc77" in (missionNamespace getVariable ["tre_sys_radio_noRadioIds", createHashMap]), true] call TT_check;
["#146 other radios still get IDs meanwhile", (["ACRE_PRC343", 5] call TT_give) find "acre_prc343_id_", 0] call TT_check;
[[], {((tre_sys_server_radioIdMap select 1) select ((tre_sys_server_radioIdMap select 0) find "acre_prc77")) resize 0}] remoteExec ["call", 2];
tre_sys_radio_noRadioIds = createHashMap;
tre_sys_radio_requestingNewId = false;
["#146 the radio gets its ID when one is free again", [{(["ACRE_PRC77"] call TT_idsOf) isNotEqualTo []}, 10] call TT_wait, true] call TT_check;
sleep 1;
private _ids = ([player] call tre_sys_core_fnc_getGear) select {"_id_" in _x};
["#146 every radio has its own ID", [count _ids, count (_ids arrayIntersect _ids), count tre_sys_radio_oldUniqueItemList], [5, 5, 5]] call TT_check;

// ---- Signal between two radios through the extension
_b = (["ACRE_PRC152"] call TT_idsOf) param [0, ""];
_c = (["ACRE_PRC148"] call TT_idsOf) param [0, ""];
TT_link = [_c, _b];
["#149 signal with the antennas' upright axes", [{
    private _signal = [{([50, 5000] + TT_link) call tre_sys_signal_fnc_getSignalCore}] call TT_run;
    _signal isEqualType [] && {(_signal param [1, -992]) > -100}
}, 5] call TT_wait, true] call TT_check;
["#149 antennas have an upright axis", count ((([{[TT_link select 0] call tre_sys_components_fnc_findAntenna}] call TT_run) select 0) param [4, []]), 3] call TT_check;
["#132 current channel of the PRC-152", (([{[TT_link select 1, "getCurrentChannelData"] call tre_sys_data_fnc_dataEvent}] call TT_run) getVariable ["mode", ""]), "singleChannel"] call TT_check;

// A result that comes after the end of its transmission goes nowhere
[{
    [50, 5000, TT_link select 0, TT_link select 1] call tre_sys_signal_fnc_getSignalCore;
    [TT_link select 0, "handleEndTransmission", [TT_link select 1]] call tre_sys_signal_fnc_handleEndTransmission;
}] call TT_run;
sleep 1;
TT_cached = 0;
{ TT_cached = TT_cached + count _y } forEach tre_sys_signal_signalCache;
["late signal result leaves nothing behind", TT_cached, 0] call TT_check;
// Straight from this scheduled script, not through TT_run
TT_answers = 0;
for "_i" from 1 to 500 do { ["antenna_status", [], true, {TT_answers = TT_answers + 1}] call tre_sys_core_fnc_callExt };
["threaded calls of a scheduled script are all answered", [{TT_answers == 500}, 10] call TT_wait, true] call TT_check;
["and forgotten", call TT_pendingCalls, 0] call TT_check;
TT_signal = nil;
private _antenna = ["ACRE_123CM_VHF_TNC", eyePos player, [0, 1, 0]];
["calculateSignal starts", [60, 5000, _antenna, ["acre_123cm_vhf_tnc", (eyePos player) vectorAdd [0, 500, 0], [0, 1, 0]], {TT_signal = _this}, "mine"] call tre_api_fnc_calculateSignal, true] call TT_check;
["calculateSignal answers", [{!isNil "TT_signal"}, 5] call TT_wait, true] call TT_check;
["calculateSignal gives a signal and the argument", (TT_signal select 0) > -120 && {(TT_signal select 1) isEqualTo "mine"}, true] call TT_check;
["calculateSignal refuses an unknown antenna", [60, 5000, _antenna, ["no_antenna", [0, 0, 5], [0, 1, 0]], {}] call tre_api_fnc_calculateSignal, false] call TT_check;

// ---- Radio menu
["#140 radio menu opens", [{[_this] call tre_sys_radio_fnc_openRadio}, _b] call TT_run, true] call TT_check;
["#140 and shows", [{dialog}, 3] call TT_wait, true] call TT_check;
["#140 radio counts as open", [_b, "getState", "radioGuiOpened"] call tre_sys_data_fnc_dataEvent, true] call TT_check;
closeDialog 0;
sleep 0.5;
["#140 radio counts as closed", [_b, "getState", "radioGuiOpened"] call tre_sys_data_fnc_dataEvent, false] call TT_check;

// ---- Borrowed radios
private _group = createGroup [civilian, true];
TT_other = _group createUnit ["C_man_1", player getPos [3, 0], [], 0, "NONE"];
TT_radio = _c;
[{[TT_radio, player] call tre_sys_external_fnc_startUsingExternalRadio}] call TT_run;
[{[TT_radio, TT_other] call tre_sys_external_fnc_startUsingExternalRadio}] call TT_run;
["#134 a radio that is passed on has the new user", [TT_radio] call tre_sys_external_fnc_getExternalRadioUser, TT_other] call TT_check;
[TT_radio, "setState", ["radioUsedExternally", [false, objNull]]] call tre_sys_data_fnc_dataEvent;
ACRE_ACTIVE_EXTERNAL_RADIOS = [];
ACRE_EXTERNALLY_USED_PERSONAL_RADIOS = [];
ACRE_EXTERNALLY_USED_MANPACK_RADIOS = [];
{ player removeItem _x } forEach (([player] call tre_sys_core_fnc_getGear) select {"_id_" in _x});
sleep 1.5;
ACRE_ACTIVE_RADIO = "acre_prc152_id_511";
[{["acre_prc152_id_511"] call tre_sys_radio_fnc_stopUsingRadio}] call TT_run;
["#134 returning the only radio leaves none active", call TT_active, ""] call TT_check;
if (isNil "ACRE_ACTIVE_RADIO") then {ACRE_ACTIVE_RADIO = ""};

// ---- God mode
player setVariable ["tre_sys_core_ts3id", tre_sys_core_ts3id];
TT_other setVariable ["tre_sys_core_ts3id", 77];
private _spectators = ACRE_SPECTATORS_LIST;
ACRE_SPECTATORS_LIST = [77];
["#136 isSpectator of a spectator", [{[TT_other] call tre_api_fnc_isSpectator}] call TT_run, true] call TT_check;
ACRE_SPECTATORS_LIST = [78];
["#136 isSpectator of another unit", [{[TT_other] call tre_api_fnc_isSpectator}] call TT_run, false] call TT_check;
ACRE_SPECTATORS_LIST = _spectators;
["#136 targets of the current channel", ([{[-1] call tre_api_fnc_godModeGetGroupTargets}] call TT_run) isEqualType [], true] call TT_check;
[[player], 0, 0] call tre_api_fnc_godModeModifyGroup;
[true, false] call tre_api_fnc_godModeConfigureAccess;
["#136 text to group 1 needs the group permission", [{["test", 0] call tre_sys_godmode_fnc_sendText}] call TT_run, false] call TT_check;
[false, true] call tre_api_fnc_godModeConfigureAccess;
["#136 text to group 1 with the group permission", [{["test", 0] call tre_sys_godmode_fnc_sendText}] call TT_run, true] call TT_check;
["#136 speaking to group 1 starts", [{[1] call tre_sys_godmode_fnc_handlePttKeyPress; tre_sys_godmode_speaking}] call TT_run, true] call TT_check;
[false, false] call tre_api_fnc_godModeConfigureAccess;
["#136 and stops after the access is gone", [{[1] call tre_sys_godmode_fnc_handlePttKeyPressUp; tre_sys_godmode_speaking}] call TT_run, false] call TT_check;

// ---- Infantry phone: only the second of three networks
TT_phoneVehicle = createVehicle ["B_MBT_01_cannon_F", player getPos [20, 90], [], 0, "NONE"];
private _networks = [["first", "First", "1st", ""], ["second", "Second", "2nd", ""], ["third", "Third", "3rd", ""]];
TT_phoneVehicle setVariable ["tre_sys_intercom_intercomNames", _networks];
TT_phoneVehicle setVariable ["tre_sys_intercom_infantryPhoneIntercom", [_networks select 1, _networks select 2]];
// The seats need stations for all three networks as well
{TT_phoneVehicle setVariable [_x, nil]} forEach (TT_phoneVehicle getVariable ["tre_sys_intercom_intercomStations", []]);
[{[TT_phoneVehicle, [["driver"], ["driver"], ["driver"]], [[], [], []], [[], [], []], [0, 0, 0], [[], [], []]] call tre_sys_intercom_fnc_configIntercomStations}] call TT_run;
TT_phoneActions = {
    ([{[TT_phoneVehicle, player, [0, 0, 0]] call tre_sys_intercom_fnc_infantryPhoneChildrenActions}] call TT_run) apply {(_x select 0) select 6}
};
["#135 phone offers its own networks", (call TT_phoneActions) apply {_x select 0}, [1, 2]] call TT_check;
TT_config = [{[TT_phoneVehicle] call tre_sys_intercom_fnc_configInfantryPhone; TT_phoneVehicle getVariable "tre_sys_intercom_infantryPhoneIntercom"}] call TT_run;
["#135 phone of a vehicle for all networks", TT_config, _networks] call TT_check;
TT_phoneVehicle setVariable ["tre_sys_intercom_infantryPhoneIntercom", [_networks select 1, _networks select 2]];
player moveInDriver TT_phoneVehicle;
[{vehicle player == TT_phoneVehicle}, 5] call TT_wait;
["#135 calling from inside rings the chosen network", (call TT_phoneActions) apply {_x}, [1, 2]] call TT_check;
moveOut player;
sleep 1;
deleteVehicle TT_phoneVehicle;

// ---- API
["#137 isKindOf the radio type", [{["ACRE_PRC152_ID_1", "ACRE_PRC152"] call tre_api_fnc_isKindOf}] call TT_run, true] call TT_check;
["#137 isKindOf a class further up", [{["ACRE_PRC152_ID_1", "ACRE_BaseRadio"] call tre_api_fnc_isKindOf}] call TT_run, true] call TT_check;
["#137 isKindOf another radio", [{["ACRE_PRC152_ID_1", "ACRE_PRC343"] call tre_api_fnc_isKindOf}] call TT_run, false] call TT_check;
private _languages = [[west, "TT_a", "TT_b"], [east, "TT_c"]];
_languages call tre_api_fnc_babelSetupMission;
sleep 1;
["#137 babelSetupMission leaves its input alone", _languages, [[west, "TT_a", "TT_b"], [east, "TT_c"]]] call TT_check;
["#137 babelSetupMission sets the languages of the side", ACRE_SPOKEN_LANGUAGES apply {(tre_sys_core_languages select _x) select 0}, ["TT_a", "TT_b"]] call TT_check;

["ACRE_PRC152", "default", "tt_preset"] call tre_api_fnc_copyPreset;
private _count = count (([["ACRE_PRC152", "tt_preset"], {_this call tre_api_fnc_getPresetData}] call {params ["_p", "_f"]; _p call _f}) getVariable "channels");
["#131 field of the last channel can be set", [{["ACRE_PRC152", "tt_preset", _this, "label", "LAST"] call tre_api_fnc_setPresetChannelField}, _count] call TT_run, true] call TT_check;
["#131 and read", [{["ACRE_PRC152", "tt_preset", _this, "label"] call tre_api_fnc_getPresetChannelField}, _count] call TT_run, "LAST"] call TT_check;
{
    [format ["#131 field of channel %1 is not set", _x], [{["ACRE_PRC152", "tt_preset", _this, "label", "NO"] call tre_api_fnc_setPresetChannelField}, _x] call TT_run, false] call TT_check;
    [format ["#131 field of channel %1 is not read", _x], [{["ACRE_PRC152", "tt_preset", _this, "label"] call tre_api_fnc_getPresetChannelField}, _x] call TT_run, "<nil>"] call TT_check;
} forEach [0, -3, _count + 1, _count + 2];
TT_channel = [{["ACRE_PRC152", "tt_preset", _this - 1] call tre_api_fnc_getPresetChannelData}, _count] call TT_run;
["#131 channel data is read, counted from 0", TT_channel getVariable ["description", ""], "LAST"] call TT_check;
["#131 channel data past the end", [{["ACRE_PRC152", "tt_preset", _this] call tre_api_fnc_getPresetChannelData}, _count] call TT_run, "<nil>"] call TT_check;
["#131 channel data is set", [{["ACRE_PRC152", "tt_preset", 4, TT_channel] call tre_api_fnc_setPresetChannelData}] call TT_run, true] call TT_check;
TT_channel setVariable ["description", "CHANGED"];
["#131 as a copy", ["ACRE_PRC152", "tt_preset", 5, "label"] call tre_api_fnc_getPresetChannelField, "LAST"] call TT_check;
["#131 channel data must be a hash", [{["ACRE_PRC152", "tt_preset", 4, "text"] call tre_api_fnc_setPresetChannelData}] call TT_run, false] call TT_check;
["#131 the default preset did not change", (["ACRE_PRC152", "default", 5, "label"] call tre_api_fnc_getPresetChannelField) == "LAST", false] call TT_check;

player addItemToBackpack "ACRE_PRC343";
sleep 3;
[{[] call compile preprocessFileLineNumbers "\z\tre\addons\api\fnc_tests.sqf"}] call TT_run;
["tre_api_fnc_tests", tre_api_testResults select {!(_x select 1)}, []] call TT_check;

// ---- PRC-343: a weak signal is heard breaking up, down to -105 dBm (the plugin's digital voice is gone at about -107)
private _prr = ["ACRE_PRC343"] call TT_give;
TT_hear = {
    params ["_id", "_dbm"];
    [_id] call tre_sys_radio_fnc_resetReception;
    count ([_id, "handleMultipleTransmissions", [[player, "ACRE_PRC343_ID_999", [((_dbm + 110) / 30) max 0, _dbm]]], [], false] call tre_sys_prc343_fnc_handleMultipleTransmissions)
};
["#78 PRC-343 under -105 dBm: nothing", [{_this call TT_hear}, [_prr, -108]] call TT_run, 0] call TT_check;
["#78 PRC-343 at -103 dBm: opens", [{_this call TT_hear}, [_prr, -103]] call TT_run, 1] call TT_check;
[{[_this] call tre_sys_radio_fnc_resetReception}, _prr] call TT_run;

// ---- Ground spike antenna: message and cable go back to the player who connected it, whoever has the radio
TT_gsaRadio = ["ACRE_PRC152"] call TT_give;
TT_gsaVehicle = createVehicle ["B_MRAP_01_F", player getPos [6, 60], [], 0, "NONE"];
TT_gsa = "vhf30108spike" createVehicle (player getPos [2, 0]);
TT_gsaPlayer = player;
{publicVariable _x} forEach ["TT_gsaRadio", "TT_gsaVehicle", "TT_gsa", "TT_gsaPlayer", "TT_other"];
TT_gsaEvents = [];
private _noteHandler = ["tre_sys_gsa_notifyPlayer", {TT_gsaEvents pushBack (_this select 0)}] call CBA_fnc_addEventHandler;
private _ropeHandler = ["tre_sys_core_handleConnectorRopeEvent", {TT_gsaEvents pushBack (_this select 0)}] call CBA_fnc_addEventHandler;
private _disconnected = localize "STR_TRE_sys_gsa_disconnected";
// Runs on the server, right after telling it who has the radio (the radio tracker corrects that again)
TT_onServer = {
    params ["_owner", "_code"];
    TT_gsaEvents = [];
    [[_owner, _code], {
        params ["_owner", "_code"];
        tre_sys_server_masterIdTable setVariable [TT_gsaRadio, if (_owner isEqualTo []) then {nil} else {_owner}]; // []: nobody has it
        call _code;
    }] remoteExecCall ["call", 2];
};
// Every case starts without a cable, also if the one before failed
TT_dropCable = { [{[false] call tre_sys_core_fnc_handleConnectorRope; true}] call TT_run };
TT_gsaConnect = {
    [[TT_gsaPlayer, TT_gsaPlayer], {[TT_gsa, TT_gsaRadio, TT_gsaPlayer] call tre_sys_gsa_fnc_connectServer}] call TT_onServer;
    [{!isNull tre_sys_core_connectorRope && {(TT_gsa getVariable ["tre_sys_gsa_connectedRadio", ""]) != ""}}, 5] call TT_wait
};
["antenna connects with a cable", call TT_gsaConnect, true] call TT_check;
[[TT_gsaVehicle, TT_gsaVehicle], {[TT_gsa, TT_gsaPlayer] call tre_sys_gsa_fnc_disconnectServer}] call TT_onServer;
sleep 1;
["antenna of a radio in an empty vehicle's rack: message and cable", TT_gsaEvents, [_disconnected, false]] call TT_check;
["and the cable is gone", isNull tre_sys_core_connectorRope, true] call TT_check;

call TT_dropCable;
call TT_gsaConnect;
[[], {[[TT_gsa, TT_gsaRadio, 100, TT_gsaPlayer]] call tre_sys_gsa_fnc_externalAntennaPFH}] call TT_onServer;
sleep 1;
["antenna of a lost radio: message and cable", TT_gsaEvents, [_disconnected, false]] call TT_check;

call TT_dropCable;
call TT_gsaConnect;
[[TT_gsaPlayer, TT_gsaPlayer], {[TT_gsa, TT_other] call tre_sys_gsa_fnc_disconnectServer}] call TT_onServer;
sleep 1;
["antenna disconnected by somebody else: they keep their own cable", {_x isEqualTo false} count TT_gsaEvents, 1] call TT_check;
["and both get a message", {_x isEqualType ""} count TT_gsaEvents, 2] call TT_check;
["tre_sys_gsa_notifyPlayer", _noteHandler] call CBA_fnc_removeEventHandler;
["tre_sys_core_handleConnectorRopeEvent", _ropeHandler] call CBA_fnc_removeEventHandler;
deleteVehicle TT_gsa;
deleteVehicle TT_gsaVehicle;

// ---- Remember radio channels and push-to-talk order
TT_models = ["ACRE_PRC152", "ACRE_PRC152", "ACRE_PRC148", "ACRE_PRC343", "ACRE_PRC117F", "ACRE_BF888S", "ACRE_SEM52SL", "ACRE_PRC77", "ACRE_PRC163"];
TT_dropRadios = {
    { player removeItem _x } forEach (([player] call tre_sys_core_fnc_getGear) select {"_id_" in _x});
    sleep 1.5;
};
// The radios again, as after a respawn or in the next mission
TT_giveAll = {
    call TT_dropRadios;
    TT_models apply {[_x] call TT_give}
};
// What the player does on the radio's own controls
TT_tune = {
    params ["_id", "_channel"];
    tre_sys_radio_currentRadioDialog = _id;
    ["setCurrentChannel", _channel] call tre_sys_data_fnc_guiDataEvent;
    tre_sys_radio_currentRadioDialog = "";
    true
};
TT_channels = { _this apply {[_x, "getCurrentChannel"] call tre_sys_data_fnc_dataEvent} };
TT_state = { params ["_id", "_name"]; [_id, "getState", _name] call tre_sys_data_fnc_dataEvent };
// By name: allVariables does not list the profile in multiplayer
TT_keys = ["tre_ptt_order", "tre_channel_acre_prc152_1"] + (TT_models apply {format ["tre_channel_%1_0", toLower _x]}) + ["tre_channel_acre_sem70_0"];
TT_saved = { TT_keys select {!isNil {profileNamespace getVariable _x}} };
TT_clearSaved = { {profileNamespace setVariable [_x, nil]} forEach TT_keys };

removeAllItems player;
removeBackpack player;
player addBackpack "B_Carryall_mcamo";
sleep 1.5;
call TT_clearSaved;
tre_sys_core_rememberChannel = false;
private _radios = call TT_giveAll;
private _fresh = [{_this call TT_channels}, _radios] call TT_run;
[{[_this select 0, 6] call TT_tune}, _radios] call TT_run;
["remember off: nothing is saved", call TT_saved, []] call TT_check;

tre_sys_core_rememberChannel = true;
_radios = call TT_giveAll;
["remember on, nothing saved: channels of the mission", [{_this call TT_channels}, _radios] call TT_run, _fresh] call TT_check;
[{
    params ["_152a", "_152b", "_148", "_343", "_117", "_bf", "_sem52", "_77", "_163"];
    [_152a, 6] call TT_tune;
    [_152b, 3] call TT_tune;
    [_148, 5] call TT_tune;
    [_343, 20] call TT_tune;
    [_117, 8] call TT_tune;
    [_bf, 4] call TT_tune;
    [_sem52, 7] call TT_tune;
    [_77, "setStateCritical", ["band", 1]] call tre_sys_data_fnc_dataEvent;
    [_77, [5, 11]] call TT_tune;
    [_163, "+"] call tre_sys_prc163_fnc_panelKey;
    [_163, "RIGHT"] call tre_sys_prc163_fnc_panelKey;
    [_163, "PRE", 0] call tre_sys_prc163_fnc_panelKey;
    [_163, "LEFT"] call tre_sys_prc163_fnc_panelKey; // which channel has focus is not saved
    true
}, _radios] call TT_run;
private _tuned = [{_this call TT_channels}, _radios] call TT_run;
private _receivers = +([_radios select 8, "receivers"] call TT_state);
["remember: the PRC-163 test turned both channels", _receivers apply {_x select 0}, [1, 0]] call TT_check;
private _freq77 = [_radios select 7, "frequencyTX"] call TT_state;
// Third radio on the first key, then the second PRC-152
[{["", "", [_this select 2, [] call tre_api_fnc_getMultiPushToTalkAssignment, 0]] call tre_ace_interact_fnc_actionSetMTT}, _radios] call TT_run;
[{["", "", [_this select 1, [] call tre_api_fnc_getMultiPushToTalkAssignment, 1]] call tre_ace_interact_fnc_actionSetMTT}, _radios] call TT_run;
["remember on: every radio is saved", (TT_keys - (call TT_saved)), ["tre_channel_acre_sem70_0"]] call TT_check;
private _oldRadios = _radios;
private _order = ([] call tre_api_fnc_getMultiPushToTalkAssignment) select [0, 3] apply {_oldRadios find _x};
["remember: push-to-talk order of the test", _order select [0, 2], [2, 1]] call TT_check;

_radios = call TT_giveAll;
["remember: every model is back on its channel", [{_this call TT_channels}, _radios] call TT_run, _tuned] call TT_check;
["remember: two PRC-152 keep their own channels", [{(_this select [0, 2]) call TT_channels}, _radios] call TT_run, [6, 3]] call TT_check;
["remember: PRC-163 channels and selectors", ([_radios select 8, "receivers"] call TT_state) apply {[_x select 0, _x select 3, _x select 4]}, _receivers apply {[_x select 0, _x select 3, _x select 4]}] call TT_check;
["remember: PRC-77 frequency", [_radios select 7, "frequencyTX"] call TT_state, _freq77] call TT_check;
["remember: push-to-talk order", (([] call tre_api_fnc_getMultiPushToTalkAssignment) select [0, 3]) apply {_radios find _x}, _order] call TT_check;

// The mission goes first, for this mission only
[{[_this select 0, 12] call tre_api_fnc_setRadioChannel}, _radios] call TT_run;
["remember: a mission channel is not saved", profileNamespace getVariable "tre_channel_acre_prc152_0", [6]] call TT_check;
private _mission = [_radios select 1, _radios select 0];
[{[_this] call tre_api_fnc_setMultiPushToTalkAssignment}, _mission] call TT_run;
player removeItem (_radios select 3);
sleep 1.5;
["remember: a push-to-talk order of the mission stays", ([] call tre_api_fnc_getMultiPushToTalkAssignment) select [0, 2], _mission] call TT_check;
_radios = call TT_giveAll;
["remember: the mission channel comes back after a respawn", [{(_this select [0, 2]) call TT_channels}, _radios] call TT_run, [11, 3]] call TT_check;
ACRE_ACTIVE_RADIO = _radios select 0;
[{[1] call tre_sys_core_fnc_switchChannelFast}] call TT_run;
["remember: the channel keys are a choice of the player", profileNamespace getVariable "tre_channel_acre_prc152_0", [12]] call TT_check;

// The radio in second place keeps it when the first is lost
player removeItem (_radios select 0);
sleep 1.5;
private _again = ["ACRE_PRC152"] call TT_give;
["remember: a replaced first radio does not move the second", [{_this call TT_channels}, [_again, _radios select 1]] call TT_run, [12, 3]] call TT_check;

// SEM 70: a dialled frequency, then a preset (on its own, the backpack is full)
call TT_dropRadios;
private _sem70 = ["ACRE_SEM70"] call TT_give;
[{
    [_this, "setStateCritical", ["MHzKnobPosition", 12]] call tre_sys_data_fnc_dataEvent;
    [_this, "setStateCritical", ["kHzKnobPosition", 9]] call tre_sys_data_fnc_dataEvent;
    [_this, 10] call TT_tune;
}, _sem70] call TT_run;
call TT_dropRadios;
_sem70 = ["ACRE_SEM70"] call TT_give;
private _dialled = [{
    private _data = [_this, "getCurrentChannelData"] call tre_sys_data_fnc_dataEvent;
    round (1000 * (_data getVariable ["frequencyTX", 0]))
}, _sem70] call TT_run;
["remember: SEM 70 dialled frequency in kHz", _dialled, 42225] call TT_check;
[{
    [_this, "setStateCritical", ["manualChannelSelection", 0]] call tre_sys_data_fnc_dataEvent;
    [_this, "setState", ["MemorySlotKnobPosition", 4]] call tre_sys_data_fnc_dataEvent;
    [_this, 4] call TT_tune;
}, _sem70] call TT_run;
call TT_dropRadios;
_sem70 = ["ACRE_SEM70"] call TT_give;
["remember: SEM 70 preset", [{["manualChannelSelection", "functionKnobPosition", "MemorySlotKnobPosition", "currentChannel"] apply {[_sem70, _x] call TT_state}}] call TT_run, [0, 1, 4, 4]] call TT_check;

// Values that do not fit
profileNamespace setVariable ["tre_channel_acre_prc152_0", [500]];
profileNamespace setVariable ["tre_channel_acre_prc152_1", "text"];
profileNamespace setVariable ["tre_ptt_order", ["text", [1]]];
_radios = call TT_giveAll;
["remember: values that do not fit are ignored", [{(_this select [0, 2]) call TT_channels}, _radios] call TT_run, _fresh select [0, 2]] call TT_check;
call TT_clearSaved;
tre_sys_core_rememberChannel = false;
saveProfileNamespace;
call TT_dropRadios;

// ---- Battlefield sound: paused with the map open and while it closes (sound mods play up to 1.1 s of paper then)
["background: on without the map", [{(tre_sys_core_radioBackgroundState param [1, false])}, 10] call TT_wait, true] call TT_check;
openMap true;
["background: paused with the map open", [{(tre_sys_core_radioBackgroundState param [3, ""]) == "map"}, 5] call TT_wait, true] call TT_check;
openMap false;
waitUntil {!visibleMap};
sleep 1.2;
["background: still paused while the map closes", tre_sys_core_radioBackgroundState param [3, ""], "map"] call TT_check;
["background: on again after it", [{(tre_sys_core_radioBackgroundState param [1, false])}, 5] call TT_wait, true] call TT_check;

// ---- Battlefield sound: paused while music plays, also when the mission removed all music event handlers
removeAllMusicEventHandlers "MusicStart";
removeAllMusicEventHandlers "MusicStop";
private _track = configName (("getNumber (_x >> 'duration') > 60" configClasses (configFile >> "CfgMusic")) select 0);
private _duration = getNumber (configFile >> "CfgMusic" >> _track >> "duration");
0 fadeMusic 1;
playMusic _track;
["background: paused while music plays", [{(tre_sys_core_radioBackgroundState param [3, ""]) == "music"}, 3] call TT_wait, true] call TT_check;
// Near its end only now: Arma drops a start position that late while the track is not loaded yet
playMusic [_track, _duration - 4];
sleep 1;
["background: still paused near the end of the track", tre_sys_core_radioBackgroundState param [3, ""], "music"] call TT_check;
["background: on again when the track ends", [{(tre_sys_core_radioBackgroundState param [1, false])}, 12] call TT_wait, true] call TT_check;
playMusic "";

// ---- The voice connection is lost while the radio key is held and somebody else talks
// In TeamSpeak the player's own stop also comes back and frees the radio. The stand-in for TeamSpeak does not send it,
// so the test frees the radio itself after a normal transmission.
private _ptt = ["ACRE_PRC152"] call TT_give;
[_ptt] call tre_api_fnc_setCurrentRadio;
TT_ownState = { [ACRE_LOCAL_SPEAKING, ACRE_BROADCASTING_RADIOID, tre_sys_core_pttKeyDown] };
TT_transmits = { [{ACRE_LOCAL_SPEAKING && {ACRE_BROADCASTING_RADIOID != ""}}, 5] call TT_wait };
TT_loseConnection = { ["tre_arma", "disconnected", "test"] call tre_sys_io_fnc_handleExtensionCallback; true };
[{[-1] call tre_sys_core_fnc_handleMultiPttKeyPress}] call TT_run;
["lost connection: the test transmits", call TT_transmits, true] call TT_check;
[{tre_sys_core_speakers pushBackUnique TT_other}] call TT_run;
[TT_loseConnection] call TT_run;
["lost connection: it comes back", [{tre_sys_io_pipeCode == "1"}, 15] call TT_wait, true] call TT_check;
sleep 2;
["lost connection: the own transmission has ended", call TT_ownState, [false, "", false]] call TT_check;
["lost connection: so has the other talker", TT_other in tre_sys_core_speakers, false] call TT_check;
[{[-1] call tre_sys_core_fnc_handleMultiPttKeyPressUp}] call TT_run;
sleep 1;
[{ACRE_BROADCASTING_RADIOID = ""; tre_sys_core_speakers = []; true}] call TT_run;

[{[-1] call tre_sys_core_fnc_handleMultiPttKeyPress}] call TT_run;
["lost connection: the next transmission starts", call TT_transmits, true] call TT_check;
[{call TT_loseConnection; [-1] call tre_sys_core_fnc_handleMultiPttKeyPressUp}] call TT_run;
[{tre_sys_io_pipeCode == "1"}, 15] call TT_wait;
sleep 2;
["lost connection: a key released meanwhile frees the radio", call TT_ownState, [false, "", false]] call TT_check;
[{ACRE_BROADCASTING_RADIOID = ""; true}] call TT_run;
[{[-1] call tre_sys_core_fnc_handleMultiPttKeyPress}] call TT_run;
["lost connection: and it transmits again", call TT_transmits, true] call TT_check;
[{[-1] call tre_sys_core_fnc_handleMultiPttKeyPressUp}] call TT_run;
["lost connection: and stops", [{!ACRE_LOCAL_SPEAKING && {!tre_sys_core_pttKeyDown}}, 5] call TT_wait, true] call TT_check;
[{ACRE_BROADCASTING_RADIOID = ""; true}] call TT_run;
call TT_dropRadios;

// ---- The voice app tells us about a talker before Arma knows their unit (still loading, just joined or respawned)
// Units made here one after the other get network IDs at a steady distance, so the ID of the next one can be told.
TT_lateGroup = createGroup civilian;
TT_makeLate = { TT_lateGroup createUnit ["C_man_1", player getPos [3, 90], [], 0, "NONE"] };
TT_nextNetId = {
    private _ids = [call TT_makeLate, call TT_makeLate] apply {(netId _x) splitString ":"};
    (_ids select 1) params ["_owner", "_last"];
    format ["%1:%2", _owner, 2 * parseNumber _last - parseNumber (_ids select 0 select 1)]
};
TT_lateId = [{call TT_nextNetId}] call TT_run;
[{["4242", "0", TT_lateId, "0"] call tre_sys_core_fnc_remoteStartSpeaking}] call TT_run;
["#172 talker without a unit: not heard yet", isNull objectFromNetId TT_lateId, true] call TT_check;
TT_late = [{call TT_makeLate}] call TT_run;
["#172 the test guessed the network ID", netId TT_late, TT_lateId] call TT_check;
["#172 heard as soon as their unit exists", [{TT_late in tre_sys_core_speakers}, 5] call TT_wait, true] call TT_check;
[{["4242", TT_lateId] call tre_sys_core_fnc_remoteStopSpeaking}] call TT_run;
["#172 and stops", TT_late in tre_sys_core_speakers, false] call TT_check;
TT_lateId = [{call TT_nextNetId}] call TT_run;
[{["4243", "0", TT_lateId, "0"] call tre_sys_core_fnc_remoteStartSpeaking}] call TT_run;
[{["4243", TT_lateId] call tre_sys_core_fnc_remoteStopSpeaking}] call TT_run;
TT_late = [{call TT_makeLate}] call TT_run;
sleep 1.5;
["#172 stopped before their unit exists: not started", [netId TT_late, TT_late in tre_sys_core_speakers], [TT_lateId, false]] call TT_check;
{deleteVehicle _x} forEach units TT_lateGroup;

// ---- A saved loadout with an old radio ID, applied while the server hands out that same ID
removeBackpack player;
player addBackpack "B_Carryall_mcamo";
sleep 1.5;
TT_staleId = nil;
[[], {
    private _index = (tre_sys_server_radioIdMap select 0) find "acre_prc152";
    private _taken = if (_index == -1) then {[]} else {(tre_sys_server_radioIdMap select 1) select _index};
    private _free = 1;
    while {_free in _taken} do {_free = _free + 1};
    TT_staleId = format ["acre_prc152_id_%1", _free];
    publicVariable "TT_staleId";
}] remoteExec ["call", 2];
[{!isNil "TT_staleId"}, 5] call TT_wait;
[{
    tre_sys_core_arsenalOpen = true; // holds the radio monitor until the answer is here
    tre_sys_data_radioData setVariable [TT_staleId, nil];
    (backpackContainer player) addItemCargoGlobal [TT_staleId, 1];
    ["acre_getRadioId", [player, "ACRE_PRC152", "tre_sys_radio_returnRadioId"]] call CBA_fnc_serverEvent;
}] call TT_run;
["stale ID: the server hands out the ID of the loadout", [{!isNil {tre_sys_data_radioData getVariable TT_staleId}}, 5] call TT_wait, true] call TT_check;
tre_sys_core_arsenalOpen = false;
sleep 4;
private _staleRadios = ["ACRE_PRC152"] call TT_idsOf;
["stale ID: the player has one PRC-152", count _staleRadios, 1] call TT_check;
TT_staleRadio = _staleRadios param [0, ""];
["stale ID: it is switched on", [{[TT_staleRadio, "getOnOffState"] call tre_sys_data_fnc_dataEvent}] call TT_run, 1] call TT_check;
["stale ID: it can be shared", [{[TT_staleRadio] call tre_sys_external_fnc_isRadioShared}] call TT_run, false] call TT_check;
[{[TT_staleRadio] call tre_api_fnc_setCurrentRadio}] call TT_run;
[{[-1] call tre_sys_core_fnc_handleMultiPttKeyPress}] call TT_run;
["stale ID: it transmits", call TT_transmits, true] call TT_check;
[{[-1] call tre_sys_core_fnc_handleMultiPttKeyPressUp}] call TT_run;
[{!ACRE_LOCAL_SPEAKING && {!tre_sys_core_pttKeyDown}}, 5] call TT_wait;
[{ACRE_BROADCASTING_RADIOID = ""; true}] call TT_run;
call TT_dropRadios;

// ---- Vehicle racks: the server asked for them before anybody was connected
["#137 racks are ready after the first player joined", [{[TT_vehicle] call tre_api_fnc_areVehicleRacksInitialized && {([TT_vehicle] call tre_api_fnc_getVehicleRacks) isNotEqualTo []}}, 20] call TT_wait, true] call TT_check;
[{(([TT_vehicle] call tre_api_fnc_getVehicleRacks) findIf {([_x] call tre_api_fnc_getMountedRackRadio) != ""}) != -1}, 20] call TT_wait;
player moveInDriver TT_vehicle;
[{vehicle player == TT_vehicle}, 5] call TT_wait;
sleep 2;
TT_rackRadio = ((([TT_vehicle] call tre_api_fnc_getVehicleRacks) apply {[_x] call tre_api_fnc_getMountedRackRadio}) select {_x != ""}) param [0, ""];
["#137 their radio is mounted", TT_rackRadio find "acre_prc117f_id_", 0] call TT_check;
[{[TT_vehicle, player, TT_rackRadio] call tre_sys_rack_fnc_startUsingMountedRadio}] call TT_run;
["#145 rack radio in use", TT_rackRadio in ACRE_ACCESSIBLE_RACK_RADIOS, true] call TT_check;
private _extra = ["ACRE_PRC148"] call TT_give;
["#138 a new radio in the inventory keeps the rack radio active", call TT_active, toLower TT_rackRadio] call TT_check;
[{[TT_rackRadio] call tre_sys_radio_fnc_openRadio}] call TT_run;
sleep 1.5;
["#134 rack radio menu opens and stays open", dialog, true] call TT_check;
closeDialog 0;
sleep 1.5;
[{[TT_rackRadio] call tre_sys_radio_fnc_openRadio}] call TT_run;
sleep 1.5;
["#134 and opens again after closing", dialog, true] call TT_check;
closeDialog 0;
sleep 1;

private _oldUnit = player;
player setDamage 1;
[{alive player}, 30] call TT_wait;
[{!isNull player && {alive player}}, 30] call TT_wait;
sleep 4;
["respawned on foot", player != _oldUnit && {isNull objectParent player}, true] call TT_check;
["#145 no rack radio after respawning on foot", ACRE_ACCESSIBLE_RACK_RADIOS + ACRE_HEARABLE_RACK_RADIOS, []] call TT_check;
["#145 the rack monitor has stopped", tre_sys_rack_rackPFH, -1] call TT_check;
// Out of the seat first: when a body is deleted in it, Arma sometimes keeps the seat taken and moveInDriver does nothing
moveOut _oldUnit;
sleep 1;
deleteVehicle _oldUnit;
sleep 1;
player moveInDriver TT_vehicle;
sleep 3;
["back in the vehicle", vehicle player == TT_vehicle, true] call TT_check;
[{[TT_vehicle, player, TT_rackRadio] call tre_sys_rack_fnc_startUsingMountedRadio}] call TT_run;
sleep 2.5;
["#145 rack radio works again in the vehicle", TT_rackRadio in ACRE_ACCESSIBLE_RACK_RADIOS, true] call TT_check;
moveOut player;
sleep 3;
["#145 getting out ends it", ACRE_ACCESSIBLE_RACK_RADIOS + ACRE_HEARABLE_RACK_RADIOS, []] call TT_check;

// ---- Mission setup module with a full inventory (last: it hands out radios)
removeAllItems player;
removeBackpack player;
player addBackpack "B_AssaultPack_khk";
while {player canAdd "ACE_fieldDressing"} do {player addItem "ACE_fieldDressing"};
private _logic = createVehicleLocal ["Land_HelipadEmpty_F", [0, 0, 0], [], 0, "NONE"];
_logic setVariable ["DefaultRadio", "ACRE_PRC117F"];
["#137 basicMissionSetup runs with a full inventory", [{[_this, [], true] call AcreModules_fnc_basicMissionSetup}, _logic] call TT_run, true] call TT_check;
sleep 2;
(format ["INFO #126 hashes: %1 in use, %2 in the pool", count ACRE_FAST_HASH_CREATED_HASHES + count ACRE_FAST_HASH_CREATED_HASHES_NEW, count ACRE_FAST_HASH_POOL]) call TT_log;
