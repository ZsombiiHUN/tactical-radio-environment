// @check RADIO-01 Two players whose loadouts have the same radio ID get two working radios
// @setups mp
// @tags radios
// @timeout 90

["server", { count (missionNamespace getVariable ["tre_sys_data_syncedClients", []]) }, ">=", 2, "clients with radio data", 40] call skd_fnc_expectOn;

// The ID the server hands out next
private _taken = (tre_sys_server_radioIdMap select 1) param [(tre_sys_server_radioIdMap select 0) find "acre_prc152", []];
private _free = 1;
while {_free in _taken} do { _free = _free + 1 };
private _id = format ["acre_prc152_id_%1", _free];

[["p1", "p2"], { removeBackpack player; player addBackpack "B_Carryall_mcamo"; player addItemToBackpack (_this select 0); true }, [_id]] call skd_fnc_onEach;
private _radio = {
    private _radios = ([player] call tre_sys_core_fnc_getGear) select {"acre_prc152" in toLower _x};
    if (count _radios != 1) exitWith {str _radios};
    _radios = _radios select 0;
    if ("_id_" in _radios && {!tre_sys_radio_requestingNewId} && {[_radios] call tre_sys_data_fnc_isRadioInitialized} && {([_radios, "getOnOffState"] call tre_sys_data_fnc_dataEvent) isEqualTo 1}) then {"works"} else {_radios}
};
[["p1", "p2"], _radio, "==", "works", "the PRC-152", 25] call skd_fnc_expectEach;
private _ids = [["p1", "p2"], { (([player] call tre_sys_core_fnc_getGear) select {"acre_prc152" in toLower _x}) select 0 }] call skd_fnc_onEach;
[_ids get "p1", "!=", _ids get "p2", "radio IDs of the two players"] call skd_fnc_expect;
