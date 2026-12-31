// @check RADIO-02 The ID of a radio that is gone before the answer comes is free again at once
// @setups mp
// @tags radios
// @timeout 90

["server", { count (missionNamespace getVariable ["tre_sys_data_syncedClients", []]) }, ">=", 2, "clients with radio data", 40] call skd_fnc_expectOn;
private _count = { { "acre_prc148" in toLower _x } count tre_sys_server_masterIdList };
private _before = ["server", _count] call skd_fnc_on;

private _requested = ["p1", {
    player addItem "ACRE_PRC148";
    private _end = diag_tickTime + 5;
    private _requested = false;
    waitUntil {
        isNil {
            if (tre_sys_radio_requestingNewId) then { player removeItem "ACRE_PRC148"; _requested = true };
        };
        _requested || {diag_tickTime > _end}
    };
    _requested
}] call skd_fnc_on;
[_requested, "==", true, "an ID was requested, and the radio removed"] call skd_fnc_expect;
["p1", { !tre_sys_radio_requestingNewId }, "the answer came", 5] call skd_fnc_waitUntil;
["p1", { ([player] call tre_sys_core_fnc_getGear) findIf {"acre_prc148" in toLower _x} }, "==", -1, "p1 has no PRC-148"] call skd_fnc_expectOn;
["server", _count, "==", _before, "PRC-148 IDs in use on the server", 5] call skd_fnc_expectOn;
["all", { { "acre_prc148" in _x && {!isNil {tre_sys_data_radioData getVariable _x}} } count (allVariables tre_sys_data_radioData) }, "==", _before, "PRC-148 records", 5] call skd_fnc_expectEach;
