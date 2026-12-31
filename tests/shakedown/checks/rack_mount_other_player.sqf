// @check RACK-03 A radio mounted by a mission is set up while another player sits in the vehicle
// @setups mp
// @tags racks
// @timeout 90

private _players = ["p1", "p2"] apply { [_x] call skd_fnc_player };
["server", { count (missionNamespace getVariable ["tre_sys_data_syncedClients", []]) }, ">=", 2, "clients with radio data", 40] call skd_fnc_expectOn;
private _worker = [] call tre_api_fnc_getRackPlayer;
private _other = ["p1", "p2"] select ((_players find _worker) == 0);
private _vehicle = ["B_MRAP_01_F", AGLToASL [4030, 4040, 0], 0] call skd_fnc_create;

// An empty rack, added while nobody is inside
[_vehicle] call tre_api_fnc_initVehicleRacks;
["server", { [_this select 0] call tre_api_fnc_areVehicleRacksInitialized }, "==", true, "racks initialized", 15, [_vehicle]] call skd_fnc_expectOn;
private _before = count ([_vehicle] call tre_api_fnc_getVehicleRacks);
[_vehicle, ["ACRE_VRC110", "Empty rack", "Empty", true, ["inside"], [], "", [], []]] call tre_api_fnc_addRackToVehicle;
["server", { count ([_this select 0] call tre_api_fnc_getVehicleRacks) }, "==", _before + 1, "racks on the vehicle", 15, [_vehicle]] call skd_fnc_expectOn;
private _rack = ([_vehicle] call tre_api_fnc_getVehicleRacks) select _before;
[["server", "p1", "p2"], { (tre_sys_data_radioData getVariable [_this select 0, locationNull]) getVariable ["name", ""] }, "==", "Empty rack", "name of the rack", 10, [_rack]] call skd_fnc_expectEach;

[_other, { player moveInDriver (_this select 0) }, [_vehicle]] call skd_fnc_on;
["server", { !isNull driver (_this select 0) }, "the other player drives", 10, [_vehicle]] call skd_fnc_waitUntil;
[_rack, "ACRE_PRC152"] call tre_api_fnc_mountRackRadio;
[["server", "p1", "p2"], {
    private _radio = [_this select 0] call tre_sys_rack_fnc_getMountedRadio;
    "_id_" in toLower _radio && {[_radio] call tre_sys_data_fnc_isRadioInitialized}
}, "==", true, "the mounted radio works", 15, [_rack]] call skd_fnc_expectEach;
