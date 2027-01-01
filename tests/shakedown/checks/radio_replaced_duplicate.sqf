// @check RADIO-04 A second radio with the same ID gets its own ID and keeps the channel
// @setups mp
// @tags radios
// @timeout 90

["server", { count (missionNamespace getVariable ["tre_sys_data_syncedClients", []]) }, ">=", 2, "clients with radio data", 40] call skd_fnc_expectOn;
["p1", { player addItem "ACRE_PRC152"; true }] call skd_fnc_on;
private _find = { (([player] call tre_sys_core_fnc_getGear) select {"acre_prc152_id_" in toLower _x}) param [0, ""] };
["p1", _find, "!=", "", "p1's PRC-152 has an ID", 15] call skd_fnc_expectOn;
private _id = ["p1", _find] call skd_fnc_on;
["p1", { [_this select 0, "setCurrentChannel", 5] call tre_sys_data_fnc_dataEvent; true }, [_id]] call skd_fnc_on;
["p2", { ([_this select 0, "getCurrentChannel"] call tre_sys_data_fnc_dataEvent) }, "==", 5, "p2 knows the channel", 15, [_id]] call skd_fnc_expectOn;

["p2", { player addItem (_this select 0); true }, [_id]] call skd_fnc_on;
// The server looks for duplicates every 10 seconds
[["server"], {
    private _radios = allPlayers apply { (([_x] call tre_sys_core_fnc_getGear) select {"acre_prc152_id_" in toLower _x}) param [0, ""] };
    count (_radios arrayIntersect _radios) == 2 && {!("" in _radios)}
}, "==", true, "both have their own ID", 25] call skd_fnc_expectEach;
[["p1", "p2"], {
    private _id = (([player] call tre_sys_core_fnc_getGear) select {"acre_prc152_id_" in toLower _x}) param [0, ""];
    [_id, "getCurrentChannel"] call tre_sys_data_fnc_dataEvent
}, "==", 5, "channel", 10] call skd_fnc_expectEach;
["server", { count tre_sys_server_unacknowledgedIds }, "==", 0, "IDs nobody confirmed", 5] call skd_fnc_expectOn;
[["p1", "p2"], { { player removeItem _x } forEach (([player] call tre_sys_core_fnc_getGear) select {"acre_prc152" in toLower _x}); true }] call skd_fnc_onEach;
