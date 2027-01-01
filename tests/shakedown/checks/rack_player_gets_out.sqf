// @check RACK-02 Racks are set up although the player who got in is out again before the server answers
// @setups mp
// @tags racks
// @timeout 90

private _players = ["p1", "p2"] apply { [_x] call skd_fnc_player };
["server", { count (missionNamespace getVariable ["tre_sys_data_syncedClients", []]) }, ">=", 2, "clients with radio data", 40] call skd_fnc_expectOn;
private _other = ["p1", "p2"] select ((_players find ([] call tre_api_fnc_getRackPlayer)) == 0);
private _vehicle = ["B_MRAP_01_F", AGLToASL [4030, 4020, 0], 0] call skd_fnc_create;
[_other, { !isNull (_this select 0) }, "the vehicle exists", 10, [_vehicle]] call skd_fnc_waitUntil;

// What getting in starts; nobody is in the vehicle when the answer comes
[_other, { isNil { [_this select 0] call tre_sys_rack_fnc_initVehicle } }, [_vehicle]] call skd_fnc_on;
["server", { [_this select 0] call tre_api_fnc_areVehicleRacksInitialized }, "==", true, "racks initialized", 15, [_vehicle]] call skd_fnc_expectOn;

private _expected = count (configProperties [configOf _vehicle >> "AcreRacks", "isClass _x", true]);
[count ([_vehicle] call tre_api_fnc_getVehicleRacks), "==", _expected, "racks on the vehicle"] call skd_fnc_expect;
// Some racks are empty from the start
private _radios = count (configProperties [configOf _vehicle >> "AcreRacks", "isClass _x && {getText (_x >> 'mountedRadio') != ''}", true]);
[_radios, ">", 0, "racks with a radio in the vehicle's config"] call skd_fnc_expect;
[["server", "p1", "p2"], {
    {
        private _radio = [_x] call tre_sys_rack_fnc_getMountedRadio;
        "_id_" in toLower _radio && {[_radio] call tre_sys_data_fnc_isRadioInitialized}
    } count ([_this select 0] call tre_api_fnc_getVehicleRacks)
}, "==", _radios, "working radios in the racks", 10, [_vehicle]] call skd_fnc_expectEach;
