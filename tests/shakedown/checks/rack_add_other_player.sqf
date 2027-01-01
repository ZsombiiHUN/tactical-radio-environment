// @check RACK-01 A rack added by a mission is set up while another player sits in the vehicle
// @setups mp
// @tags racks
// @timeout 90

private _players = ["p1", "p2"] apply { [_x] call skd_fnc_player };
["both players have the radio data", {
    ["server", { count (missionNamespace getVariable ["tre_sys_data_syncedClients", []]) }, ">=", 2, "clients with radio data", 40] call skd_fnc_expectOn;
}] call skd_fnc_step;

// TRE gives the work to the first player, so the other one gets in
private _worker = [] call tre_api_fnc_getRackPlayer;
private _other = ["p1", "p2"] select ((_players find _worker) == 0);
private _vehicle = ["B_MRAP_01_F", AGLToASL [4030, 4000, 0], 0] call skd_fnc_create;

["the other player gets in, the vehicle's own racks work", {
    [_other, { !isNull (_this select 0) }, "the vehicle exists", 10, [_vehicle]] call skd_fnc_waitUntil;
    [_other, { player moveInDriver (_this select 0) }, [_vehicle]] call skd_fnc_on;
    ["server", { [_this select 0] call tre_api_fnc_areVehicleRacksInitialized }, "==", true, "racks initialized", 15, [_vehicle]] call skd_fnc_expectOn;
}] call skd_fnc_step;
private _before = count ([_vehicle] call tre_api_fnc_getVehicleRacks);

["the mission adds a rack", {
    [_vehicle, ["ACRE_VRC110", "Test rack", "Test", true, ["inside"], [], "ACRE_PRC152", [], []]] call tre_api_fnc_addRackToVehicle;
    ["server", { count ([_this select 0] call tre_api_fnc_getVehicleRacks) }, "==", _before + 1, "racks on the vehicle", 15, [_vehicle]] call skd_fnc_expectOn;
}] call skd_fnc_step;
private _rack = ([_vehicle] call tre_api_fnc_getVehicleRacks) select _before;

[["server", "p1", "p2"], {
    private _data = tre_sys_data_radioData getVariable [_this select 0, locationNull];
    _data getVariable ["name", "<no data>"]
}, "==", "Test rack", "name of the new rack", 10, [_rack]] call skd_fnc_expectEach;
[["server", "p1", "p2"], {
    private _radio = [_this select 0] call tre_sys_rack_fnc_getMountedRadio;
    "_id_" in toLower _radio && {[_radio] call tre_sys_data_fnc_isRadioInitialized} && {([_radio, "getOnOffState"] call tre_sys_data_fnc_dataEvent) isEqualTo 1}
}, "==", true, "its radio works", 10, [_rack]] call skd_fnc_expectEach;
