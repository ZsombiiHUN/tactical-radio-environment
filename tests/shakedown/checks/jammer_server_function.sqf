// @check JAM-01 A server function started by a client with remoteExec can add, switch and remove a jammer
// @setups server-one
// @tags jamming
// @timeout 60

private _box = ["Land_WoodenBox_F", AGLToASL [4040, 4000, 0], 0] call skd_fnc_create;
["server", {
    T_box = _this select 0;
    T_result = [];
    T_work = {
        private _id = [T_box, 100] call tre_api_fnc_addJammer;
        private _added = _id in tre_sys_jamming_globalJammers;
        private _off = [_id, false] call tre_api_fnc_setJammerState;
        T_result pushBack [_id != "", _added, _off, [_id] call tre_api_fnc_removeJammer, _id in tre_sys_jamming_globalJammers];
    };
    isNil { call T_work };
    true
}, [_box]] call skd_fnc_on;
["p1", { [] remoteExecCall ["T_work", 2]; true }] call skd_fnc_on;
private _good = [true, true, true, true, false];
["server", { T_result }, "==", [_good, _good], "ID, added, switched, removed, still there", 5] call skd_fnc_expectOn;

["a client's own request is still checked", {
    ["server", { tre_sys_jamming_clientJammers = 2; true }] call skd_fnc_on;
    private _id = ["p1", { [_this select 0] call tre_api_fnc_addJammer }, [_box]] call skd_fnc_on;
    ["p1", { private _end = diag_tickTime + 2; waitUntil { diag_tickTime > _end }; true }] call skd_fnc_on;
    ["server", { tre_sys_jamming_clientJammers = 0; (_this select 0) in tre_sys_jamming_globalJammers }, "==", false, "refused jammer is there", 1, [_id]] call skd_fnc_expectOn;
}] call skd_fnc_step;
