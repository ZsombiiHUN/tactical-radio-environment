// @check SETUP-02 A picked up radio and the racks of a vehicle work
// @tags radios racks
// @timeout 90

["p1", { missionNamespace getVariable ["ACRE_DATA_SYNCED", false] }, "p1 has the radio data", 40] call skd_fnc_waitUntil;
["p1", { player addItem "ACRE_PRC117F"; removeBackpack player; player addBackpack "B_Carryall_mcamo"; player addItemToBackpack "ACRE_PRC117F"; true }] call skd_fnc_on;
["p1", {
    private _radios = ([player] call tre_sys_core_fnc_getGear) select {"acre_prc117f" in toLower _x};
    _radios isNotEqualTo [] && {_radios findIf {!("_id_" in toLower _x) || {!([_x] call tre_sys_data_fnc_isRadioInitialized)}} == -1}
}, "==", true, "every PRC-117F p1 carries works", 15] call skd_fnc_expectOn;

private _vehicle = ["B_MRAP_01_F", AGLToASL [4030, 4100, 0], 0] call skd_fnc_create;
["p1", { !isNull (_this select 0) }, "the vehicle exists", 10, [_vehicle]] call skd_fnc_waitUntil;
["p1", { player moveInDriver (_this select 0); true }, [_vehicle]] call skd_fnc_on;
["server", { [_this select 0] call tre_api_fnc_areVehicleRacksInitialized }, "==", true, "racks initialized", 15, [_vehicle]] call skd_fnc_expectOn;
["server", { count ([_this select 0] call tre_api_fnc_getVehicleRacks) }, "==", 2, "racks on the vehicle", 5, [_vehicle]] call skd_fnc_expectOn;
["p1", {
    {
        private _radio = [_x] call tre_sys_rack_fnc_getMountedRadio;
        "_id_" in toLower _radio && {[_radio] call tre_sys_data_fnc_isRadioInitialized}
    } count ([_this select 0] call tre_api_fnc_getVehicleRacks)
}, "==", 1, "working radios in the racks", 10, [_vehicle]] call skd_fnc_expectOn;
["server", { count tre_sys_server_unacknowledgedIds }, "==", 0, "IDs nobody confirmed", 5] call skd_fnc_expectOn;
