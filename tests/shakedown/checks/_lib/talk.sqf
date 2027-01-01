// Helpers on any client: T_give (radio class -> ID), T_listen, T_log (messages to the voice app), T_sent (how many start with)
T_give = {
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
if (isNil "T_log") then { T_log = [] };
// Takes the place of TRE's own per-frame flush: keeps every message and looks connected
T_listen = {
    {
        if ("tre_sys_io_outbox" in str (_x select 0) || {(_x select 0) isEqualTo tre_sys_io_fnc_flushMessages}) then {
            _x set [0, {
                tre_sys_io_pipeCode = "1";
                { if !("MasterOverride" in _x) then { T_log pushBack _x } } forEach tre_sys_io_outbox;
                tre_sys_io_outbox = [];
            }];
        };
    } forEach cba_common_eachFrameHandlerArray;
    tre_sys_io_pipeCode = "1";
    T_log = [];
};
T_sent = { private _p = _this; { (_x find _p) == 0 } count T_log };
true
