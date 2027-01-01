// Helpers on any client: C_give (radio class -> ID), C_wait (seconds), C_listen, C_log (messages to the voice app), C_core
C_give = {
    private _base = toLower _this;
    private _old = ([player] call tre_sys_core_fnc_getGear) apply { toLower _x };
    if (isNull unitBackpack player) then { player addBackpack "B_Carryall_khk" };
    private _space = player canAdd _this;
    player addItem _this;
    private _id = "";
    private _end = diag_tickTime + 15;
    waitUntil {
        _id = ((([player] call tre_sys_core_fnc_getGear) apply { toLower _x }) - _old) select { (_base + "_id_") in _x } param [0, ""];
        (_id != "" && {[_id] call tre_sys_data_fnc_isRadioInitialized}) || {diag_tickTime > _end}
    };
    if (_id == "") then { throw format ["no ID for %1, space %2", _this, _space] };
    _id
};
C_wait = { private _end = diag_tickTime + _this; waitUntil { diag_tickTime > _end } };
if (isNil "C_log") then { C_log = [] };
// Takes the place of TRE's own per-frame flush: keeps every message and looks connected
C_listen = {
    {
        if ("tre_sys_io_outbox" in str (_x select 0) || {(_x select 0) isEqualTo tre_sys_io_fnc_flushMessages}) then {
            _x set [0, {
                tre_sys_io_pipeCode = "1";
                { if !("MasterOverride" in _x) then { C_log pushBack _x } } forEach tre_sys_io_outbox;
                tre_sys_io_outbox = [];
            }];
        };
    } forEach cba_common_eachFrameHandlerArray;
    tre_sys_io_pipeCode = "1";
    C_log = [];
};
// Starts the speaking loop, which waits for the ID from the voice app
C_core = { tre_sys_core_ts3id = 8; private _end = diag_tickTime + 10; waitUntil { ACRE_CORE_INIT || {diag_tickTime > _end} }; ACRE_CORE_INIT };
// Racks of a vehicle that have a working radio: [rack, radio]
C_mounted = { (([_this] call tre_api_fnc_getVehicleRacks) apply { [_x, [_x] call tre_sys_rack_fnc_getMountedRadio] }) select { "_id_" in toLower (_x select 1) } };
// Racks wired to the intercom at the player's station
C_wired = {
    private _station = _this getVariable [[_this, player] call tre_sys_intercom_fnc_getStationVariableName, []];
    if (_station isEqualTo []) exitWith { [] };
    ([_station select 0, "wiredRacks"] call CBA_fnc_hashGet) select { (_x select 0) != "" }
};
true
