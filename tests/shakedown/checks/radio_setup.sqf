// @check RSETUP-01 Zeus radio setup from a client of a dedicated server: refused without Zeus, then gives, tunes, names and replaces radios, and every machine agrees
// @setups server-one
// @tags radios zeus
// @timeout 170
private _p1 = ["p1"] call skd_fnc_player;
["p1", { missionNamespace getVariable ["ACRE_DATA_SYNCED", false] }, "p1 has the radio data", 40] call skd_fnc_waitUntil;
["p1", {
    removeAllItems player;
    removeBackpack player;
    player addBackpack "B_Carryall_mcamo";
    skd_radio = {
        private _class = toLower _this;
        private _index = (items player) findIf { (_class + "_id_") in toLower _x };
        if (_index < 0) then { "" } else { toLower ((items player) select _index) }
    };
    skd_send = {
        params ["_rows", ["_mode", 0], ["_keep", false], ["_scope", ["all", 0]]];
        ["setup", [[[_scope, _rows]], [_mode, _keep, true, true]]] call tre_sys_radiosetup_fnc_sendRequest;
        true
    };
    true
}] call skd_fnc_on;
private _send = { _this call skd_send };
private _carried = { private _all = (items player) select { "acre_" in toLower _x }; _all = _all apply { (toLower _x) splitString "_" select 1 }; _all sort true; _all };

["server", { ["forget", []] call tre_sys_radiosetup_fnc_serverRequest }] call skd_fnc_on;
// Not Zeus yet
["p1", _send, [[["ACRE_PRC152", 3, 0, -2, "", false] select [0, 5]]]] call skd_fnc_on;
uiSleep 2;
["p1", _carried, "==", [], "refused: not a Zeus", 2] call skd_fnc_expectOn;
["server", {
    skd_curator = (createGroup sideLogic) createUnit ["ModuleCurator_F", [0, 0, 0], [], 0, "NONE"];
    (_this select 0) assignCurator skd_curator;
    true
}, [_p1]] call skd_fnc_on;
["server", { getAssignedCuratorLogic (_this select 0) isEqualTo skd_curator }, "the server has p1 as Zeus", 15, [_p1]] call skd_fnc_waitUntil;

// Missing radios, one of them for leaders only, one for members only
["p1", _send, [[["ACRE_PRC152", 3, 1, 1, "HIGHER"], ["ACRE_PRC163", [5, 7], 0, 2, "OVERLORD"], ["ACRE_PRC343", [2, 3], 0, -1, ""], ["ACRE_PRC148", 4, 2, -2, ""]]]] call skd_fnc_on;
["p1", _carried, "==", ["prc152", "prc163", "prc343"], "gets what is for everybody and for leaders", 15] call skd_fnc_expectOn;
["p1", { !("" in (["ACRE_PRC152", "ACRE_PRC163", "ACRE_PRC343"] apply { _x call skd_radio })) }, "every radio has its ID", 15] call skd_fnc_waitUntil;
private _ids = ["p1", { ["ACRE_PRC152", "ACRE_PRC163", "ACRE_PRC343"] apply { _x call skd_radio } }] call skd_fnc_on;
// Number, name and ear as every machine has them
private _state = {
    params ["_radioA", "_radioB", "_radioC"];
    private _get = { [_this select 0, "getState", _this select 1] call tre_sys_data_fnc_dataEvent };
    private _name = { params ["_radio", "_index"]; (([_radio, "channels"] call _get) select _index) getVariable "description" };
    [
        [_radioA, "getCurrentChannel"] call tre_sys_data_fnc_dataEvent, [_radioA, 2] call _name, [_radioA, 3] call _name,
        ([_radioB, "receivers"] call _get) apply { [_x select 0, _x select 2] }, [_radioB, 4] call _name,
        [_radioC, "getCurrentChannel"] call tre_sys_data_fnc_dataEvent
    ]
};
// (A headless client has no radio data)
{ [_x, _state, "==", [2, "HIGHER", "FMLOSVOC04", [[4, -1], [6, 1]], "OVERLORD", 33], "channels, names and ears on " + _x, 12, _ids] call skd_fnc_expectOn } forEach ["p1", "server"];
["p1", { [] call tre_api_fnc_getMultiPushToTalkAssignment }, "==", _ids, "talk keys in the order of the rows", 5] call skd_fnc_expectOn;

// Tuning only: nothing new, M2 alone stays
["p1", _send, [[["ACRE_PRC163", [9, -1], 0, -2, ""], ["ACRE_PRC117F", 2, 0, -2, ""]], 1]] call skd_fnc_on;
{ [_x, { ([_this select 1, "getState", "receivers"] call tre_sys_data_fnc_dataEvent) apply { _x select 0 } }, "==", [8, 6], "only M1 changes on " + _x, 12, _ids] call skd_fnc_expectOn } forEach ["p1", "server"];
["p1", _carried, "==", ["prc152", "prc163", "prc343"], "no radio added by tuning", 2] call skd_fnc_expectOn;

// Wrong values
{ ["p1", _send, _x] call skd_fnc_on } forEach [
    [[["ACRE_PRC152", 1e10, 0, -2, ""]]], [[["B_Soldier_F", 1, 0, -2, ""]]], [[["ACRE_PRC152", 1, 7, -2, ""]]],
    [[["ACRE_PRC152", 1, 0, -2, "A NAME THAT IS MUCH TOO LONG"]]], [[["ACRE_PRC152", [1], 0, -2, ""]]], [[["ACRE_PRC152", 1, 0, -2, ""]], 5]
];
uiSleep 2;
["p1", { [_this select 0, "getCurrentChannel"] call tre_sys_data_fnc_dataEvent }, "==", 2, "wrong values are refused", 2, _ids] call skd_fnc_expectOn;

// Kept: a player who has lost the radios gets them again
["p1", { [[["ACRE_PRC152", 6, 0, -2, "KEPT"], ["ACRE_PRC152", 8, 0, -2, ""]], 2, true, ["side", west]] call skd_send }] call skd_fnc_on;
["p1", _carried, "==", ["prc152", "prc152"], "all radios replaced", 15] call skd_fnc_expectOn;
private _channels = { private _all = ((items player) select { "_id_" in toLower _x }) apply { [_x, "getChannelDescription"] call tre_sys_data_fnc_dataEvent }; _all sort true; _all };
["p1", _channels, "==", ["06 - KEPT", "08 - FMLOSVOC08"], "two radios of one kind", 10] call skd_fnc_expectOn;
["all", { count tre_sys_radiosetup_keptSetups }, "==", 1, "kept on every machine", 5] call skd_fnc_expectEach;
["p1", { { player removeItem _x } forEach (items player); [] call tre_sys_radiosetup_fnc_applyKept; true }] call skd_fnc_on;
["p1", _channels, "==", ["06 - KEPT", "08 - FMLOSVOC08"], "and given again", 15] call skd_fnc_expectOn;
["p1", { ["forget", []] call tre_sys_radiosetup_fnc_sendRequest; true }] call skd_fnc_on;
["all", { count tre_sys_radiosetup_keptSetups }, "==", 0, "forgotten on every machine", 5] call skd_fnc_expectEach;

// No room
["p1", { removeAllItems player; removeBackpack player; removeVest player; player forceAddUniform "U_B_CombatUniform_mcam"; true }] call skd_fnc_on;
["p1", _send, [[["ACRE_PRC117F", 1, 0, -2, ""], ["ACRE_PRC343", [4, 1], 0, -2, ""]]]] call skd_fnc_on;
["p1", _carried, "==", ["prc343"], "what fits is given", 15] call skd_fnc_expectOn;
["p1", { [("ACRE_PRC343" call skd_radio), "getCurrentChannel"] call tre_sys_data_fnc_dataEvent }, "==", 3, "and tuned", 10] call skd_fnc_expectOn;

// Vehicle radio and radio check
private _car = ["C_Offroad_01_F", AGLToASL [4030, 4000, 0], 0] call skd_fnc_create;
["p1", { !isNull (_this select 0) }, "p1 sees the car", 10, [_car]] call skd_fnc_waitUntil;
["p1", { ["vehicle", [_this select 0, "ACRE_PRC117F"]] call tre_sys_radiosetup_fnc_sendRequest; true }, [_car]] call skd_fnc_on;
["server", { ([_this select 0] call tre_api_fnc_getVehicleRacks) apply { "prc117f_id" in toLower ([_x] call tre_sys_rack_fnc_getMountedRadio) } }, "==", [true], "the car has a radio", 20, [_car]] call skd_fnc_expectOn;
["p1", { private _logic = (createGroup sideLogic) createUnit ["Logic", [0, 0, 0], [], 0, "NONE"]; bis_fnc_curatorObjectPlaced_mouseOver = ["OBJECT", player]; [_logic] call tre_sys_radiosetup_fnc_moduleRadioCheck; true }] call skd_fnc_on;
["p1", { private _answer = tre_sys_radiosetup_checks getOrDefault [netId player, []]; [count _answer, count (_answer param [0, []])] }, "==", [2, 1], "the radio check is answered", 8] call skd_fnc_expectOn;
// The answer has a window of its own, its text fits, and the time limit does not open it again once it is closed
["p1", {
    private _display = uiNamespace getVariable ["tre_sys_radiosetup_checkDisplay", displayNull];
    private _text = ctrlPosition (_display displayCtrl 143);
    private _back = ctrlPosition (_display displayCtrl 140);
    private _close = ctrlPosition (_display displayCtrl 144);
    [!isNull _display, (_text select 3) > 0, (_back select 1) > safeZoneY && {(_back select 1) + (_back select 3) < safeZoneY + safeZoneH}, (_close select 1) + (_close select 3) < (_back select 1) + (_back select 3)]
}, "==", [true, true, true, true], "the radio check window is on the screen", 3] call skd_fnc_expectOn;
["p1", {
    (uiNamespace getVariable "tre_sys_radiosetup_checkDisplay") closeDisplay 2;
    uiSleep 0.3;
    [true] call tre_sys_radiosetup_fnc_showCheck;
    isNull (uiNamespace getVariable ["tre_sys_radiosetup_checkDisplay", displayNull])
}, "==", true, "the closed window stays closed", 3] call skd_fnc_expectOn;
