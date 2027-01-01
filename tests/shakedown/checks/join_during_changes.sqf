// @check JOIN-02 Clients that get the radio data while a radio is being changed end up with its last state
// @setups mp
// @tags join
// @timeout 90

["server", { count (missionNamespace getVariable ["tre_sys_data_syncedClients", []]) }, ">=", 2, "clients with radio data", 40] call skd_fnc_expectOn;
["p1", { player addItem "ACRE_PRC152"; true }] call skd_fnc_on;
private _find = { (([player] call tre_sys_core_fnc_getGear) select {"acre_prc152_id_" in toLower _x}) param [0, ""] };
["p1", _find, "!=", "", "p1's PRC-152 has an ID", 15] call skd_fnc_expectOn;
private _id = ["p1", _find] call skd_fnc_on;
["p2", { [_this select 0] call tre_sys_data_fnc_isRadioInitialized }, "==", true, "p2 knows the radio", 15, [_id]] call skd_fnc_expectOn;

// p1 changes the channel and the volume for 4 seconds
["p1", {
    _this spawn {
        params ["_id"];
        private _end = diag_tickTime + 4;
        private _channel = 0;
        while {diag_tickTime < _end} do {
            _channel = (_channel + 1) mod 90;
            isNil { [_id, "setCurrentChannel", _channel] call tre_sys_data_fnc_dataEvent; };
            isNil { [_id, "setVolume", _channel / 100] call tre_sys_data_fnc_dataEvent; };
            sleep 0.03;
        };
        isNil { [_id, "setCurrentChannel", 93] call tre_sys_data_fnc_dataEvent; };
        isNil { [_id, "setVolume", 0.35] call tre_sys_data_fnc_dataEvent; };
        TRE_test_changed = true;
    };
    true
}, [_id]] call skd_fnc_on;

// Meanwhile p2 asks for all data again and again, as if it had just joined
private _sync = {
    private _count = 0;
    for "_i" from 1 to (_this select 0) do {
        isNil { [] call tre_sys_data_fnc_syncData };
        private _end = diag_tickTime + 5;
        waitUntil { ACRE_DATA_SYNCED || {diag_tickTime > _end} };
        if (ACRE_DATA_SYNCED) then { _count = _count + 1 };
        sleep 0.2;
    };
    _count
};
private _count = ["p2", _sync, [12], 40] call skd_fnc_on;
[_count, "==", 12, "times the data arrived on p2"] call skd_fnc_expect;
["p1", { missionNamespace getVariable ["TRE_test_changed", false] }, "p1 is done", 10] call skd_fnc_waitUntil;

["all", { [_this select 0, "getCurrentChannel"] call tre_sys_data_fnc_dataEvent }, "==", 93, "channel", 10, [_id]] call skd_fnc_expectEach;
// getVolume returns the cube of the setting
["all", { [_this select 0, "getVolume"] call tre_sys_data_fnc_dataEvent }, "~=", [0.35 ^ 3, 0.0001], "volume", 10, [_id]] call skd_fnc_expectEach;

// Both clients ask in the same moment
private _start = serverTime + 2;
["clients", {
    _this spawn {
        params ["_start"];
        waitUntil { serverTime >= _start };
        isNil { [] call tre_sys_data_fnc_syncData };
        TRE_test_asked = true;
    };
    true
}, [_start]] call skd_fnc_onEach;
["clients", { missionNamespace getVariable ["TRE_test_asked", false] && {ACRE_DATA_SYNCED} }, "==", true, "both have the data", 15] call skd_fnc_expectEach;
["clients", { [_this select 0, "getCurrentChannel"] call tre_sys_data_fnc_dataEvent }, "==", 93, "channel after asking together", 5, [_id]] call skd_fnc_expectEach;
["clients", { TRE_test_asked = nil; true }] call skd_fnc_onEach;
["p1", { TRE_test_changed = nil; true }] call skd_fnc_on;
