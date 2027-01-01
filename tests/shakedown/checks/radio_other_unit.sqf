// @check RADIO-03 The ID for a unit the player no longer controls is free again
// @setups mp
// @tags radios
// @timeout 90

["server", { count (missionNamespace getVariable ["tre_sys_data_syncedClients", []]) }, ">=", 2, "clients with radio data", 40] call skd_fnc_expectOn;
private _known = +tre_sys_server_masterIdList;
private _p1 = ["p1"] call skd_fnc_player;

// As after a respawn: the answer names a unit that is not p1's any more
private _unit = ["C_man_1", AGLToASL [4040, 4000, 0], 0] call skd_fnc_create;
isNil { [_unit, "acre_prc77", "tre_sys_radio_returnRadioId", "", owner _p1] call tre_sys_server_fnc_onGetRadioId };
[count (tre_sys_server_masterIdList - _known), "==", 1, "IDs given out"] call skd_fnc_expect;
["server", { count (tre_sys_server_masterIdList - (_this select 0)) }, "==", 0, "IDs still in use", 5, [_known]] call skd_fnc_expectOn;
[count tre_sys_server_unacknowledgedIds, "==", 0, "IDs nobody confirmed"] call skd_fnc_expect;
