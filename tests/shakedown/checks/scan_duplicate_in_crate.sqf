// @check SCAN-02 A player's radio gets its own ID when a crate has a radio with the same one
// @setups mp
// @tags scan
// @timeout 90

["server", { count (missionNamespace getVariable ["tre_sys_data_syncedClients", []]) }, ">=", 2, "clients with radio data", 40] call skd_fnc_expectOn;
["p1", { player addItem "ACRE_PRC152"; true }] call skd_fnc_on;
private _find = { (([player] call tre_sys_core_fnc_getGear) select {"acre_prc152_id_" in toLower _x}) param [0, ""] };
["p1", _find, "!=", "", "p1's PRC-152 has an ID", 15] call skd_fnc_expectOn;
private _id = ["p1", _find] call skd_fnc_on;
["p1", { [_this select 0, "setCurrentChannel", 5] call tre_sys_data_fnc_dataEvent; true }, [_id]] call skd_fnc_on;
["server", { ([_this select 0, "getCurrentChannel"] call tre_sys_data_fnc_dataEvent) }, "==", 5, "the server knows the channel", 15, [_id]] call skd_fnc_expectOn;

["server", {
    TRE_test_crate = createVehicle ["B_supplyCrate_F", [4050, 4050, 0], [], 0, "NONE"];
    TRE_test_crate addItemCargoGlobal [_this select 0, 1];
    true
}, [_id]] call skd_fnc_on;

// The server looks for duplicates every 10 seconds, and once more before it replaces one
["p1", _find, "!=", _id, "p1's radio has an ID of its own", 30] call skd_fnc_expectOn;
["p1", _find, "!=", "", "p1 still has a radio", 5] call skd_fnc_expectOn;
["p1", {
    private _id = (([player] call tre_sys_core_fnc_getGear) select {"acre_prc152_id_" in toLower _x}) param [0, ""];
    [_id, "getCurrentChannel"] call tre_sys_data_fnc_dataEvent
}, "==", 5, "channel", 10] call skd_fnc_expectOn;
["server", { ((getItemCargo TRE_test_crate) select 0) findIf {toLower _x == (_this select 0)} != -1 }, "==", true, "the crate still has its radio", 5, [_id]] call skd_fnc_expectOn;
["server", { ((tre_sys_server_masterIdTable getVariable (_this select 0)) select 0) isEqualTo TRE_test_crate }, "==", true, "the ID belongs to the radio in the crate", 15, [_id]] call skd_fnc_expectOn;

["server", { deleteVehicle TRE_test_crate; true }] call skd_fnc_on;
["p1", { { player removeItem _x } forEach (([player] call tre_sys_core_fnc_getGear) select {"acre_prc152" in toLower _x}); true }] call skd_fnc_on;
