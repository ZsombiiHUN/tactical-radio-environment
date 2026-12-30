// TRE in-game regression test: a dedicated server and one client with the real mod (see ../run_regression.py).
// Every check prints one "TRETEST PASS/FAIL #<issue> ..." line to the log of the machine it runs on.
TT_log = { diag_log text format ["TRETEST %1", _this] };
TT_check = {
    params ["_name", ["_got", "<nil>"], "_expect"];
    (format ["%1 %2: got %3, expected %4", ["FAIL", "PASS"] select (_got isEqualTo _expect), _name, _got, _expect]) call TT_log;
};
TT_wait = {
    params ["_condition", ["_timeout", 20]];
    private _end = diag_tickTime + _timeout;
    waitUntil { sleep 0.1; (call _condition) || {diag_tickTime > _end} };
    call _condition
};
// Runs code unscheduled, like the mod does. Gives "<error>" if it did not get to its end.
TT_run = {
    params ["_code", ["_args", []]];
    TT_result = "<error>";
    isNil {
        TT_return = nil;
        TT_return = _args call _code;
        TT_result = if (isNil "TT_return") then {"<nil>"} else {TT_return};
    };
    TT_result
};

if (isServer) then {
    [] spawn {
        waitUntil { sleep 0.5; !isNil "ACRE_SERVER_INIT" && {time > 1} };
        "server start" call TT_log;
        ["test runs before a player is connected", allPlayers, []] call TT_check;

        // #137: rack functions without a player
        ["#137 mountRackRadio without players", [{["ACRE_VRC110_ID_1", "ACRE_PRC152"] call tre_api_fnc_mountRackRadio}] call TT_run, false] call TT_check;
        ["#137 unmountRackRadio without players", [{["ACRE_VRC110_ID_1", "ACRE_PRC152_ID_1"] call tre_api_fnc_unmountRackRadio}] call TT_run, false] call TT_check;
        TT_vehicle = createVehicle ["B_MRAP_01_F", [4030, 4000, 0], [], 0, "NONE"];
        ["#137 initVehicleRacks accepts a vehicle without players", [{[TT_vehicle] call tre_api_fnc_initVehicleRacks}] call TT_run, true] call TT_check;
        publicVariable "TT_vehicle";

        // #134: who has a radio open
        private _group = createGroup [civilian, true];
        TT_first = _group createUnit ["C_man_1", [4100, 4100, 0], [], 0, "NONE"];
        TT_second = _group createUnit ["C_man_1", [4105, 4100, 0], [], 0, "NONE"];
        private _openBy = { tre_sys_server_radioOpenedBy getVariable ["acre_prc152_id_500", objNull] };
        [{["acre_prc152_id_500", TT_first] call tre_sys_server_fnc_openRadioCheckRequest}] call TT_run;
        [{["acre_prc152_id_500", TT_second] call tre_sys_server_fnc_openRadioCheckRequest}] call TT_run;
        ["#134 of two players at once the first gets the radio", call _openBy, TT_first] call TT_check;
        [{["acre_prc152_id_500", true, TT_first] call tre_sys_server_fnc_openRadioUpdateState}] call TT_run;
        [{["acre_prc152_id_500", true, TT_second] call tre_sys_server_fnc_openRadioUpdateState}] call TT_run;
        [{["acre_prc152_id_500", false, TT_second] call tre_sys_server_fnc_openRadioUpdateState}] call TT_run;
        ["#134 a second player cannot take or clear the entry", call _openBy, TT_first] call TT_check;
        [{["acre_prc152_id_500", false, TT_first] call tre_sys_server_fnc_openRadioUpdateState}] call TT_run;
        ["#134 closing frees the radio", call _openBy, objNull] call TT_check;
        [{["acre_prc152_id_500", true, TT_first] call tre_sys_server_fnc_openRadioUpdateState}] call TT_run;
        TT_first setDamage 1;
        [{["acre_prc152_id_500", TT_second] call tre_sys_server_fnc_openRadioCheckRequest}] call TT_run;
        ["#134 a dead player does not keep it", call _openBy, TT_second] call TT_check;
        deleteVehicle TT_second;

        // #124: the short check of the radio tracker, with many radios in few boxes
        private _boxes = [];
        for "_i" from 1 to 6 do {
            private _box = createVehicle ["B_supplyCrate_F", [4200 + 5 * _i, 4200, 0], [], 0, "NONE"];
            clearItemCargoGlobal _box; clearWeaponCargoGlobal _box; clearMagazineCargoGlobal _box; clearBackpackCargoGlobal _box;
            _boxes pushBack _box;
        };
        TT_ids = [];
        for "_i" from 101 to 400 do {
            private _id = format ["acre_prc343_id_%1", _i];
            private _box = _boxes select (_i mod 6);
            _box addItemCargoGlobal [_id, 1];
            tre_sys_server_masterIdList pushBack _id;
            tre_sys_server_masterIdTable setVariable [_id, [_box, _box]];
            tre_sys_data_radioData setVariable [_id, call tre_main_fnc_fastHashCreate];
            TT_ids pushBack _id;
        };
        sleep 1;
        [{tre_sys_server_doFullSearch = false; tre_sys_server_nextSearchTime = diag_tickTime + 100; [] call tre_sys_server_fnc_masterIdTracker}] call TT_run;
        // A full search sets the time of the next one
        TT_searched = { tre_sys_server_nextSearchTime < diag_tickTime + 50 };
        ["#124 nothing missing, no full search", call TT_searched, false] call TT_check;
        private _took = [{
            private _start = diag_tickTime;
            for "_i" from 1 to 10 do {
                tre_sys_server_nextSearchTime = diag_tickTime + 100;
                [] call tre_sys_server_fnc_masterIdTracker;
            };
            (diag_tickTime - _start) * 100
        }] call TT_run;
        (format ["INFO #124 short check of 300 radios in 6 boxes: %1 ms", _took]) call TT_log;
        ["#124 short check of 300 radios takes under 10 ms", _took < 10, true] call TT_check;
        clearItemCargoGlobal (_boxes select 0);
        sleep 0.5;
        [{tre_sys_server_nextSearchTime = diag_tickTime + 100; [] call tre_sys_server_fnc_masterIdTracker}] call TT_run;
        ["#124 a missing radio starts a full search", call TT_searched, true] call TT_check;
        { deleteVehicle _x } forEach _boxes;

        (format ["INFO #126 hashes: %1 in use, %2 in the pool", count ACRE_FAST_HASH_CREATED_HASHES + count ACRE_FAST_HASH_CREATED_HASHES_NEW, count ACRE_FAST_HASH_POOL]) call TT_log;
        "server done" call TT_log;

        // #137: somebody whose game is still loading would miss the event
        waitUntil { sleep 0.5; allPlayers isNotEqualTo [] && {!isNil "tre_sys_data_syncedClients"} && {tre_sys_data_syncedClients isNotEqualTo []} };
        isNil {
            private _synced = tre_sys_data_syncedClients;
            tre_sys_data_syncedClients = [];
            TT_loadingPlayer = [] call tre_api_fnc_getRackPlayer;
            tre_sys_data_syncedClients = _synced;
        };
        ["#137 a player who is still loading gets no rack work", TT_loadingPlayer, objNull] call TT_check;
        ["#137 and does when ready", [] call tre_api_fnc_getRackPlayer, allPlayers select 0] call TT_check;
    };
};

// part.sqf is written by run_regression.py (--part)
if (hasInterface) then {
    // run_regression.py compares it with the first transmission
    [] spawn {
        waitUntil { missionNamespace getVariable ["ACRE_CORE_INIT", false] };
        (format ["INFO starting voice level %1", tre_api_selectableCurveScale]) call TT_log;
    };
    [] spawn {
        private _part = call compile preprocessFileLineNumbers "part.sqf";
        if (_part != "checks") then { waitUntil { sleep 0.5; !isNull player }; [] call compile preprocessFileLineNumbers "loadouts.sqf" };
        if (_part != "loadouts") then { [] call compile preprocessFileLineNumbers "client.sqf" };
        "client done" call TT_log;
    };
};
