// @check RSETUP-02 The radio setup window shows, reads and copies every kind of radio as it is, and counts channels up per group
// @setups sp server-one
// @tags radios zeus
// @timeout 120
["p1", { missionNamespace getVariable ["ACRE_DATA_SYNCED", false] }, "p1 has the radio data", 40] call skd_fnc_waitUntil;
private _p1 = ["p1"] call skd_fnc_player;
["server", {
    skd_curator = (createGroup sideLogic) createUnit ["ModuleCurator_F", [0, 0, 0], [], 0, "NONE"];
    (_this select 0) assignCurator skd_curator;
    true
}, [_p1]] call skd_fnc_on;
["server", { getAssignedCuratorLogic (_this select 0) isEqualTo skd_curator }, "the server has p1 as Zeus", 15, [_p1]] call skd_fnc_waitUntil;
// The soldier's own first radio comes with an ID from the server: wait for it, or it turns up later
["p1", { (items player) findIf { "acre_prc343_id_" in toLower _x } != -1 || { [player] call tre_api_fnc_isInitialized && { !("ItemRadio" in assignedItems player) } && { (items player) findIf { "acre_" in toLower _x } == -1 } } }, "the first radio is there", 20] call skd_fnc_waitUntil;
["p1", { { player removeItem _x } forEach ((items player) select { "acre_" in toLower _x }); [objNull] call tre_sys_radiosetup_fnc_openSetup; uiSleep 0.5; true }] call skd_fnc_on;
// Nobody carries a PRC-152: names and frequencies of the preset the side uses
["p1", {
    (uiNamespace getVariable "tre_sys_radiosetup_setupDisplay") closeDisplay 2;
    ["ACRE_PRC152", "default3"] call tre_api_fnc_setPreset;
    ["ACRE_PRC152", "default3", 2, "name", "OVERLORD"] call tre_api_fnc_setPresetChannelField;
    uiSleep 0.2;
    [objNull] call tre_sys_radiosetup_fnc_openSetup;
    [[[["ACRE_PRC152", 2, 0, -2, "", false]]]] call tre_sys_radiosetup_fnc_writeSetup;
    true
}] call skd_fnc_on;
["p1", { private _control = (uiNamespace getVariable "tre_sys_radiosetup_setupDisplay") displayCtrl 201; _control lbText lbCurSel _control }, "==", "02  OVERLORD  84.500 MHz", "channel name of the side's preset", 5] call skd_fnc_expectOn;
["p1", { ["ACRE_PRC152", "default"] call tre_api_fnc_setPreset }] call skd_fnc_on;

private _round = { [_this] call tre_sys_radiosetup_fnc_writeSetup; [] call tre_sys_radiosetup_fnc_readSetup };
{
    ["p1", _round, "==", _x, format ["setup %1", _forEachIndex], 2, _x] call skd_fnc_expectOn;
} forEach [
    [[["ACRE_PRC343", [16, 5], 1, -1, "", true], ["ACRE_PRC163", [99, -1], 2, 2, "NET", true], ["ACRE_PRC77", [31, 15], 0, 1, "", false], ["ACRE_SEM70", [34, 75], 0, 0, "", false]], 2, true, false, false],
    [[["ACRE_PRC152", 12, 0, -2, "HIGHER", false], ["ACRE_PRC117F", 100, 0, 0, "", true], ["ACRE_PRC148", 1, 1, 1, "A", false], ["ACRE_BF888S", 16, 0, 0, "", false]], 1, false, true, false],
    [[["ACRE_SEM52SL", 12, 0, -2, "", false], ["ACRE_PRC152", -1, 0, -2, "", false]], 0, false, true, true],
    [[], 0, false, true, true]
];
// Own templates: saved, loaded from the list, replaced under the same name, deleted. Those of the profile come back after
["p1", {
    skd_own = profileNamespace getVariable ["tre_zeus_radio_setups", []];
    profileNamespace setVariable ["tre_zeus_radio_setups", nil];
    skd_template = {
        params ["_channel", "_function"];
        [[[["ACRE_PRC152", _channel, 1, 1, "HIGHER", false]], 2, true, false, true]] call tre_sys_radiosetup_fnc_writeSetup;
        ((uiNamespace getVariable "tre_sys_radiosetup_setupDisplay") displayCtrl 121) ctrlSetText " My setup ";
        [] call _function;
    };
    [4, tre_sys_radiosetup_fnc_saveTemplate] call skd_template;
    [7, tre_sys_radiosetup_fnc_saveTemplate] call skd_template;
    [[], 0, false, true, true] call { [_this] call tre_sys_radiosetup_fnc_writeSetup };
    private _list = (uiNamespace getVariable "tre_sys_radiosetup_setupDisplay") displayCtrl 120;
    _list lbSetCurSel 0;
    _list lbSetCurSel 4;
    uiSleep 0.2;
    private _result = [lbSize _list, _list lbText 4, [] call tre_sys_radiosetup_fnc_readSetup];
    [] call tre_sys_radiosetup_fnc_deleteTemplate;
    _result append [lbSize _list, profileNamespace getVariable "tre_zeus_radio_setups"];
    profileNamespace setVariable ["tre_zeus_radio_setups", skd_own];
    saveProfileNamespace;
    _result
}, "==", [5, "My setup", [[["ACRE_PRC152", 7, 1, 1, "HIGHER", false]], 2, true, false, true], 4, []], "own template", 1] call skd_fnc_expectOn;

// Copying from a player gives what they really have
["p1", { removeBackpack player; player addBackpack "B_Carryall_mcamo"; { player addItemToBackpack _x } forEach ["ACRE_PRC343", "ACRE_PRC163", "ACRE_PRC77", "ACRE_SEM70"]; true }] call skd_fnc_on;
["p1", { count (player getVariable ["tre_sys_data_radioIdList", []]) }, "==", 4, "four radios with IDs", 20] call skd_fnc_expectOn;
["p1", { [["ACRE_PRC343", [5, 2]], ["ACRE_PRC163", [4, 6]], ["ACRE_PRC77", [42, 35]], ["ACRE_SEM70", [51, 675]]] call tre_api_fnc_setupRadios; true }] call skd_fnc_on;
uiSleep 1;
["p1", {
    [] call tre_sys_radiosetup_fnc_fillPlayers;
    [] call tre_sys_radiosetup_fnc_copyPlayer;
    private _rows = (([] call tre_sys_radiosetup_fnc_readSetup) select 0) apply { _x select [0, 2] };
    _rows sort true;
    _rows
}, "==", [["ACRE_PRC163", [4, 6]], ["ACRE_PRC343", [5, 2]], ["ACRE_PRC77", [42, 35]], ["ACRE_SEM70", [51, 675]]], "copied radios", 5] call skd_fnc_expectOn;
["p1", { (uiNamespace getVariable "tre_sys_radiosetup_setupDisplay") closeDisplay 2; true }] call skd_fnc_on;

// Groups count up in the order of their names, over the end of a block or the list
["p1", {
    private _groups = ["Zulu", "Alpha"] apply { private _group = createGroup [east, true]; _group setGroupId [_x]; _group };
    private _units = _groups apply { _x createUnit ["O_Soldier_F", [4050, 4050, 0], [], 0, "NONE"] };
    private _result = [[["ACRE_PRC343", [16, 1], 0, -2, "", true], ["ACRE_PRC152", 100, 0, -2, "", true], ["ACRE_PRC163", [3, 9], 0, -2, "", true], ["ACRE_PRC117F", 7, 0, -2, "", false]], ["all", 0], _units] call tre_sys_radiosetup_fnc_buildAssignments;
    _result = _result apply { [groupId (_x select 0 select 1), (_x select 1) apply { _x select 1 }] };
    { deleteVehicle _x } forEach _units;
    _result
}, "==", [["Alpha", [[16, 1], 100, [3, 9], 7]], ["Zulu", [[1, 2], 1, [4, 9], 7]]], "channels per group", 5] call skd_fnc_expectOn;
