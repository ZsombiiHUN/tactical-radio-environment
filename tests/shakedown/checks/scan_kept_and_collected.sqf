// @check SCAN-03 Radios in a rack, on a body, deep in a crate and in an open arsenal are kept, a deleted one is collected without a search every second
// @setups mp
// @tags scan
// @timeout 120

["server", { count (missionNamespace getVariable ["tre_sys_data_syncedClients", []]) }, ">=", 2, "clients with radio data", 40] call skd_fnc_expectOn;
["p1", { player addBackpack "B_Carryall_mcamo"; for "_i" from 1 to 3 do { player addItem "ACRE_PRC152" }; true }] call skd_fnc_on;
["p2", { player addItem "ACRE_PRC148"; true }] call skd_fnc_on;
private _find = { ([player] call tre_sys_core_fnc_getGear) select {(_this select 0) in toLower _x} };
["p1", { count (([player] call tre_sys_core_fnc_getGear) select {"acre_prc152_id_" in _x}) }, "==", 3, "p1's radios with an ID", 25] call skd_fnc_expectOn;
["p2", { count (([player] call tre_sys_core_fnc_getGear) select {"acre_prc148_id_" in _x}) }, "==", 1, "p2's radio with an ID", 15] call skd_fnc_expectOn;
(["p1", _find, ["acre_prc152_id_"]] call skd_fnc_on) params ["_onBody", "_inCrate", "_inArsenal"];
private _deleted = (["p2", _find, ["acre_prc148_id_"]] call skd_fnc_on) select 0;
private _all = [_onBody, _inCrate, _inArsenal];
["p1", { { [_x, "setCurrentChannel", 11 + _forEachIndex] call tre_sys_data_fnc_dataEvent } forEach _this; true }, _all] call skd_fnc_on;

// A radio in a rack
private _vehicle = ["B_MRAP_01_F", AGLToASL [4030, 4040, 0], 0] call skd_fnc_create;
[_vehicle] call tre_api_fnc_initVehicleRacks;
["server", { [_this select 0] call tre_api_fnc_areVehicleRacksInitialized }, "==", true, "racks initialized", 15, [_vehicle]] call skd_fnc_expectOn;
private _before = count ([_vehicle] call tre_api_fnc_getVehicleRacks);
[_vehicle, ["ACRE_VRC110", "Test rack", "Test", true, ["inside"], [], "ACRE_PRC152", [], []]] call tre_api_fnc_addRackToVehicle;
["server", { count ([_this select 0] call tre_api_fnc_getVehicleRacks) }, "==", _before + 1, "racks on the vehicle", 15, [_vehicle]] call skd_fnc_expectOn;
private _rack = ([_vehicle] call tre_api_fnc_getVehicleRacks) select _before;
["server", { "_id_" in toLower ([_this select 0] call tre_sys_rack_fnc_getMountedRadio) }, "==", true, "the rack has a radio", 15, [_rack]] call skd_fnc_expectOn;
private _mounted = [_rack] call tre_sys_rack_fnc_getMountedRadio;

// One on a body, one in a vest in a bag in a crate, one on a player in the arsenal, and one that is gone
["p1", { player removeItem (_this select 0); player removeItem (_this select 1); true }, [_onBody, _inCrate]] call skd_fnc_on;
["server", {
    params ["_onBody", "_inCrate"];
    TRE_test_unit = (createGroup [west, true]) createUnit ["B_Soldier_F", [4060, 4040, 0], [], 0, "NONE"];
    TRE_test_unit addBackpackGlobal "B_Kitbag_mcamo";
    (backpackContainer TRE_test_unit) addItemCargoGlobal [_onBody, 1];
    TRE_test_unit setDamage 1;
    TRE_test_crate = createVehicle ["B_supplyCrate_F", [4050, 4050, 0], [], 0, "NONE"];
    TRE_test_crate addBackpackCargoGlobal ["B_Kitbag_mcamo", 1];
    private _bags = everyContainer TRE_test_crate;
    private _bag = (_bags select (count _bags - 1)) select 1;
    _bag addItemCargoGlobal ["V_Rangemaster_belt", 1];
    ((everyContainer _bag select 0) select 1) addItemCargoGlobal [_inCrate, 1];

    TRE_test_searches = 0;
    TRE_test_next = tre_sys_server_nextSearchTime;
    TRE_test_handler = addMissionEventHandler ["EachFrame", {
        if (tre_sys_server_nextSearchTime != TRE_test_next) then {
            TRE_test_next = tre_sys_server_nextSearchTime;
            TRE_test_searches = TRE_test_searches + 1;
        };
    }];
    true
}, [_onBody, _inCrate]] call skd_fnc_on;
["p1", { [findDisplay 46] call tre_sys_core_fnc_arsenalOpen; true }] call skd_fnc_on;
["p2", { player removeItem (_this select 0); true }, [_deleted]] call skd_fnc_on;

["server", { toLower (_this select 0) in tre_sys_server_masterIdList }, "==", false, "the ID of the deleted radio is in use", 40, [_deleted]] call skd_fnc_expectOn;
// The arsenal and the deleted radio both leave the server without a radio it knows. 22 when it searched every second
["server", { removeMissionEventHandler ["EachFrame", TRE_test_handler]; TRE_test_searches }, "<=", 14, "full searches until then"] call skd_fnc_expectOn;
sleep 5;
["p1", { [] call tre_sys_core_fnc_arsenalClose; true }] call skd_fnc_on;

["server", { _this select { !(toLower _x in tre_sys_server_masterIdList) } }, "==", [], "radios that were collected by mistake", 5, _all + [_mounted, _rack]] call skd_fnc_expectOn;
{
    ["all", { [_this select 0, "getCurrentChannel"] call tre_sys_data_fnc_dataEvent }, "==", 11 + _forEachIndex, "channel of " + _x, 5, [_x]] call skd_fnc_expectEach;
} forEach _all;
["p1", { (_this select 0) in ([player] call tre_sys_core_fnc_getGear) }, "==", true, "p1 has the same radio after the arsenal", 10, [_inArsenal]] call skd_fnc_expectOn;

["server", { deleteVehicle TRE_test_unit; deleteVehicle TRE_test_crate; true }] call skd_fnc_on;
["p1", { player removeItem (_this select 0); true }, [_inArsenal]] call skd_fnc_on;
