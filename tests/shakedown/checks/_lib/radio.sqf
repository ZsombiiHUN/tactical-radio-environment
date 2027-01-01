// T_give on any client: gives a radio, returns its ID once it is set up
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
true
