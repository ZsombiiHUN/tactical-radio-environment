// @check RSETUP-03 Apply in the radio setup window gives the radios, and a kept setup gives them again after a real respawn
// @setups server-one
// @tags radios zeus
// @timeout 90
// @reset mission
private _p1 = ["p1"] call skd_fnc_player;
["p1", { missionNamespace getVariable ["ACRE_DATA_SYNCED", false] }, "p1 has the radio data", 40] call skd_fnc_waitUntil;
["server", {
    skd_curator = (createGroup sideLogic) createUnit ["ModuleCurator_F", [0, 0, 0], [], 0, "NONE"];
    (_this select 0) assignCurator skd_curator;
    true
}, [_p1]] call skd_fnc_on;
["server", { getAssignedCuratorLogic (_this select 0) isEqualTo skd_curator }, "the server has p1 as Zeus", 15, [_p1]] call skd_fnc_waitUntil;
["p1", {
    { player removeItem _x } forEach (items player);
    removeBackpack player;
    player addBackpack "B_Carryall_mcamo";
    skd_texts = {
        private _all = (((items player) select { "_id_" in toLower _x }) apply { [_x] call tre_sys_radiosetup_fnc_radioText }) select { !("PRC-343" in _x) };
        _all sort true;
        _all
    };
    [player] call tre_sys_radiosetup_fnc_openSetup;
    [[[["ACRE_PRC163", [3, 1], 1, 2, "PLATOON", false], ["ACRE_PRC152", 7, 0, -2, "", false]], 0, true, true, true]] call tre_sys_radiosetup_fnc_writeSetup;
    [] call tre_sys_radiosetup_fnc_applyClicked;
    true
}] call skd_fnc_on;
private _expected = ["AN/PRC-152: 07 - FMLOSVOC07", "AN/PRC-163: M1 03 PLATOON / M2 01 FMLOSVOC01"];
["p1", { call skd_texts }, "==", _expected, "the setup of the window", 15] call skd_fnc_expectOn;
["p1", { isNull (uiNamespace getVariable ["tre_sys_radiosetup_setupDisplay", displayNull]) }, "==", true, "the window is closed", 2] call skd_fnc_expectOn;

// A respawn gives the gear of the unit class: make room for the radios
["p1", { skd_old = player; forceRespawn player; true }] call skd_fnc_on;
["p1", { alive player && { player != skd_old } }, "p1 has respawned", 30] call skd_fnc_waitUntil;
["p1", { removeBackpack player; player addBackpack "B_Carryall_mcamo"; true }] call skd_fnc_on;
["p1", { call skd_texts }, "==", _expected, "the same radios after the respawn", 20] call skd_fnc_expectOn;
["p1", { tre_sys_radiosetup_keptSetups }, "!=", [], "the setup is kept", 2] call skd_fnc_expectOn;
["server", { ["forget", []] call tre_sys_radiosetup_fnc_serverRequest }] call skd_fnc_on;
