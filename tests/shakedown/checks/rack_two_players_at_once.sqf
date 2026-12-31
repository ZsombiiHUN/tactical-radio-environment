// @check RACK-04 Two players who get in at the same moment do not set up the racks twice
// @setups mp
// @tags racks
// @timeout 90

["server", { count (missionNamespace getVariable ["tre_sys_data_syncedClients", []]) }, ">=", 2, "clients with radio data", 40] call skd_fnc_expectOn;
private _vehicle = ["B_MRAP_01_F", AGLToASL [4030, 4060, 0], 0] call skd_fnc_create;
[["p1", "p2"], { !isNull (_this select 0) }, "==", true, "the vehicle exists", 10, [_vehicle]] call skd_fnc_expectEach;

// Each of them starts it when they see themselves as the first of the crew: the passenger, then the driver who follows
private _start = serverTime + 1.5;
[["p1", "p2"], {
    params ["_vehicle", "_start"];
    waitUntil { serverTime >= _start };
    isNil { [_vehicle] call tre_sys_rack_fnc_initVehicle }
}, [_vehicle, _start]] call skd_fnc_onEach;
["server", { [_this select 0] call tre_api_fnc_areVehicleRacksInitialized }, "==", true, "racks initialized", 15, [_vehicle]] call skd_fnc_expectOn;
["server", { diag_tickTime > (_this select 0) }, "late answers are in", 10, [diag_tickTime + 3]] call skd_fnc_waitUntil;

private _expected = count (configProperties [configOf _vehicle >> "AcreRacks", "isClass _x", true]);
[["server", "p1", "p2"], { count ([_this select 0] call tre_api_fnc_getVehicleRacks) }, "==", _expected, "racks on the vehicle", 5, [_vehicle]] call skd_fnc_expectEach;
// Some racks are empty from the start
private _radios = count (configProperties [configOf _vehicle >> "AcreRacks", "isClass _x && {getText (_x >> 'mountedRadio') != ''}", true]);
[_radios, ">", 0, "racks with a radio in the vehicle's config"] call skd_fnc_expect;
[["server", "p1", "p2"], {
    {
        private _radio = [_x] call tre_sys_rack_fnc_getMountedRadio;
        "_id_" in toLower _radio && {[_radio] call tre_sys_data_fnc_isRadioInitialized}
    } count ([_this select 0] call tre_api_fnc_getVehicleRacks)
}, "==", _radios, "working radios in the racks", 10, [_vehicle]] call skd_fnc_expectEach;
