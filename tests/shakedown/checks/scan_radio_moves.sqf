// @check SCAN-01 A radio keeps its ID and channel while it is moved between players, crates, bags, vehicles and the ground
// @setups mp
// @tags scan
// @timeout 110

["server", { count (missionNamespace getVariable ["tre_sys_data_syncedClients", []]) }, ">=", 2, "clients with radio data", 40] call skd_fnc_expectOn;
["p1", { player addItem "ACRE_PRC152"; true }] call skd_fnc_on;
private _find = { (([player] call tre_sys_core_fnc_getGear) select {"acre_prc152_id_" in toLower _x}) param [0, ""] };
["p1", _find, "!=", "", "p1's PRC-152 has an ID", 15] call skd_fnc_expectOn;
private _id = ["p1", _find] call skd_fnc_on;
["p1", { [_this select 0, "setCurrentChannel", 7] call tre_sys_data_fnc_dataEvent; true }, [_id]] call skd_fnc_on;
["p2", { [_this select 0, "getCurrentChannel"] call tre_sys_data_fnc_dataEvent }, "==", 7, "p2 knows the channel", 15, [_id]] call skd_fnc_expectOn;

// A crate with a bag in it that holds a vest, a vehicle, and something on the ground
["server", {
    TRE_test_crate = createVehicle ["B_supplyCrate_F", [4050, 4050, 0], [], 0, "NONE"];
    clearBackpackCargoGlobal TRE_test_crate;
    TRE_test_crate addBackpackCargoGlobal ["B_Kitbag_mcamo", 1];
    private _bag = (everyContainer TRE_test_crate select 0) select 1;
    clearItemCargoGlobal _bag;
    _bag addItemCargoGlobal ["V_Rangemaster_belt", 1];
    TRE_test_truck = createVehicle ["B_Truck_01_transport_F", [4070, 4050, 0], [], 0, "NONE"];
    TRE_test_holder = createVehicle ["GroundWeaponHolder", [4060, 4060, 0], [], 0, "CAN_COLLIDE"];
    TRE_test_holder addItemCargoGlobal ["FirstAidKit", 1]; // An empty one is deleted by the game
    TRE_test_places = [TRE_test_crate, _bag, (everyContainer _bag select 0) select 1, TRE_test_truck, TRE_test_holder];
    count (TRE_test_places select {!isNull _x})
}, "==", 5, "places for the radio", 10] call skd_fnc_expectOn;

// Moves at odd intervals, so that some fall between two looks of the server and some leave the radio nowhere for a second
["p1", { player removeItem (_this select 0); true }, [_id]] call skd_fnc_on;
["server", {
    params ["_id"];
    private _remove = {
        params ["_place", "_id"];
        (getItemCargo _place) params ["_items", "_counts"];
        clearItemCargoGlobal _place;
        { if (toLower _x != _id) then { _place addItemCargoGlobal [_x, _counts select _forEachIndex] } } forEach _items;
    };
    {
        _x params ["_place", "_stay", "_gap"];
        (TRE_test_places select _place) addItemCargoGlobal [_id, 1];
        sleep _stay;
        [TRE_test_places select _place, _id] call _remove;
        sleep _gap;
    } forEach [[0, 0.7, 0], [3, 1.3, 1.2], [4, 0.4, 0], [2, 2.6, 0.3], [0, 1.1, 2.4], [3, 0.2, 0], [4, 3.1, 0], [0, 0.5, 1.5]];
    true
}, [_id], 40] call skd_fnc_on;
["p2", { player addItem (_this select 0); true }, [_id]] call skd_fnc_on;

// Longer than a missing radio is kept
sleep 26;
["p2", _find, "==", _id, "ID after moving", 5] call skd_fnc_expectOn;
["all", { [_this select 0, "getCurrentChannel"] call tre_sys_data_fnc_dataEvent }, "==", 7, "channel after moving", 5, [_id]] call skd_fnc_expectEach;
["server", { ((tre_sys_server_masterIdTable getVariable (_this select 0)) select 0) isEqualTo (_this select 1) }, "==", true, "the server knows p2 has it", 5, [_id, ["p2"] call skd_fnc_player]] call skd_fnc_expectOn;
["server", { { deleteVehicle _x } forEach [TRE_test_crate, TRE_test_truck, TRE_test_holder]; true }] call skd_fnc_on;
["p2", { player removeItem (_this select 0); true }, [_id]] call skd_fnc_on;
