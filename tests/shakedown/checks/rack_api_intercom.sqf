// @check CREW-05 Racks set up by the API are wired to the intercom, and adding one keeps what the crew monitors
// @setups sp
// @tags crew
// @timeout 90

private _a = ["B_APC_Wheeled_01_cannon_F", AGLToASL [4030, 4000, 0], 0] call skd_fnc_create;
private _b = ["B_APC_Wheeled_01_cannon_F", AGLToASL [4050, 4000, 0], 0] call skd_fnc_create;
["p1", { call skd_lib_crew; true }] call skd_fnc_on;
private _wired = { count ((_this select 0) call C_wired) };

["racks set up by getting in", {
    ["p1", { player moveInCommander (_this select 0); true }, [_a]] call skd_fnc_on;
    ["p1", _wired, "==", 1, "wired racks at the station", 15, [_a]] call skd_fnc_expectOn;
    ["p1", { moveOut player; true }] call skd_fnc_on;
}] call skd_fnc_step;
["racks set up by the API before anybody gets in", {
    [_b] call tre_api_fnc_initVehicleRacks;
    ["p1", { [_this select 0] call tre_api_fnc_areVehicleRacksInitialized && {count ((_this select 0) call C_mounted) == 1} }, "==", true, "racks initialized", 15, [_b]] call skd_fnc_expectOn;
    ["p1", { player moveInCommander (_this select 0); true }, [_b]] call skd_fnc_on;
    ["p1", _wired, "==", 1, "wired racks at the station", 12, [_b]] call skd_fnc_expectOn;
}] call skd_fnc_step;
["a rack is added while the crew monitors the first one", {
    ["p1", { tre_sys_intercom_activeIntercom = 0; isNil { [controlNull, 0] call tre_sys_intercom_fnc_vic3ffcsOnMonitorKnobPress }; true }] call skd_fnc_on;
    private _first = ["p1", { ((_this select 0) call C_wired) select 0 }, [_b]] call skd_fnc_on;
    [_first select 1, ">", 0, "control: the first rack is monitored"] call skd_fnc_expect;
    [_b, ["ACRE_VRC110", "Test rack", "Test", true, ["inside"], [], "ACRE_PRC152", [], ["intercom_1"]]] call tre_api_fnc_addRackToVehicle;
    ["p1", _wired, "==", 2, "wired racks at the station", 15, [_b]] call skd_fnc_expectOn;
    ["p1", { ((_this select 0) call C_wired) select 0 }, "==", _first, "the first rack at the station", 3, [_b]] call skd_fnc_expectOn;
}] call skd_fnc_step;
