// @check SETUP-01 Another player finishes the racks when the one who started leaves the server
// @setups mp
// @tags racks
// @timeout 200

["server", { count (missionNamespace getVariable ["tre_sys_data_syncedClients", []]) }, ">=", 2, "clients with radio data", 40] call skd_fnc_expectOn;
private _vehicle = ["B_MRAP_01_F", AGLToASL [4030, 4080, 0], 0] call skd_fnc_create;
["p2", { !isNull (_this select 0) }, "the vehicle exists", 10, [_vehicle]] call skd_fnc_waitUntil;
private _known = +tre_sys_server_masterIdList;

// p2 asks for the racks and hangs in the next frame, so that the answer finds nobody
["p2", {
    _this spawn {
        sleep 0.5;
        isNil {
            _this call tre_sys_rack_fnc_initVehicle;
            [{
                private _end = diag_tickTime + 8;
                for "_i" from 0 to 1 step 0 do { if (diag_tickTime > _end) exitWith {} };
            }] call CBA_fnc_execNextFrame;
        };
    };
    true
}, [_vehicle]] call skd_fnc_on;
["server", { (tre_sys_server_masterIdList - (_this select 0)) findIf {"acre_vrc" in _x} != -1 }, "the server has given out an ID", 5, [_known]] call skd_fnc_waitUntil;
["p2"] call skd_fnc_leave;

["server", { [_this select 0] call tre_api_fnc_areVehicleRacksInitialized }, "==", true, "racks initialized", 20, [_vehicle]] call skd_fnc_expectOn;
private _expected = count (configProperties [configOf _vehicle >> "AcreRacks", "isClass _x", true]);
[["server", "p1"], { count ([_this select 0] call tre_api_fnc_getVehicleRacks) }, "==", _expected, "racks on the vehicle", 5, [_vehicle]] call skd_fnc_expectEach;
// Some racks are empty from the start
private _radios = count (configProperties [configOf _vehicle >> "AcreRacks", "isClass _x && {getText (_x >> 'mountedRadio') != ''}", true]);
[_radios, ">", 0, "racks with a radio in the vehicle's config"] call skd_fnc_expect;
[["server", "p1"], {
    {
        private _radio = [_x] call tre_sys_rack_fnc_getMountedRadio;
        "_id_" in toLower _radio && {[_radio] call tre_sys_data_fnc_isRadioInitialized}
    } count ([_this select 0] call tre_api_fnc_getVehicleRacks)
}, "==", _radios, "working radios in the racks", 10, [_vehicle]] call skd_fnc_expectEach;
["p2"] call skd_fnc_join;
