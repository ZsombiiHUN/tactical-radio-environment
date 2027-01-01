// @check CREW-07 The infantry phone can only be given to players, and is free again when its holder leaves the server
// @setups sp
// @tags crew
// @timeout 60

private _v = ["B_MBT_01_cannon_F", AGLToASL [4010, 4010, 0], 0] call skd_fnc_create;
private _ai = ["B_Soldier_F", AGLToASL [4005, 4003, 0], 0] call skd_fnc_create;
["p1", { count ((_this select 0) getVariable ["tre_sys_intercom_intercomNames", []]) }, ">", 0, "intercom ready", 15, [_v]] call skd_fnc_expectOn;
private _r = ["p1", {
    params ["_v", "_ai"];
    if (isNil "ace_interact_menu_fnc_createAction") then { ace_interact_menu_fnc_createAction = { _this } }; // Works without ACE
    player setPos (_v modelToWorld [0, -5, 0]);
    isNil { [_v, player, 1, 0, objNull, [0, 0, 0]] call tre_sys_intercom_fnc_updateInfantryPhoneStatus };
    private _holder = ((_v getVariable ["tre_sys_intercom_unitInfantryPhone", [objNull]]) select 0) isEqualTo player;
    private _give = [_ai, player] apply { count ([_x, player, [0, 0, 0]] call tre_sys_intercom_fnc_infantryPhoneChildrenActions) };
    // The entry in the ACE menu itself
    private _shown = compile getText (configFile >> "CfgVehicles" >> "CAManBase" >> "ACE_Actions" >> "ACE_MainActions" >> "ACRE_InfantryPhone" >> "condition");
    private _entries = [_ai, player] apply { private _target = _x; private _player = player; call _shown };
    // What the server does when the holder leaves
    isNil { [player] call tre_sys_intercom_fnc_handleDisconnect };
    [_holder, _give, isNil { _v getVariable "tre_sys_intercom_unitInfantryPhone" }, _entries]
}, [_v, _ai], 20] call skd_fnc_on;
[_r select 0, "==", true, "control: the player has the phone"] call skd_fnc_expect;
[_r select 1, "==", [0, 1], "actions to give the phone to [an AI, a player]"] call skd_fnc_expect;
[_r select 3, "==", [false, true], "phone entry in the menu of [an AI, a player]"] call skd_fnc_expect;
[_r select 2, "==", true, "the phone is free after its holder left"] call skd_fnc_expect;
