// @check CREW-02 An intercom broadcast ends when the broadcaster leaves the server
// @setups mp
// @tags crew
// @timeout 200

private _v = ["B_APC_Wheeled_01_cannon_F", AGLToASL [4030, 4000, 0], 0] call skd_fnc_create;
["p2", { !isNull (_this select 0) }, "the vehicle exists", 10, [_v]] call skd_fnc_waitUntil;
["p2", { player moveInCommander (_this select 0); true }, [_v]] call skd_fnc_on;
["p2", { count (vehicle player getVariable ["tre_sys_intercom_intercomNames", []]) }, ">", 0, "intercom ready", 10] call skd_fnc_expectOn;
["p2", { [1] call tre_sys_intercom_fnc_handlePttKeyPress; true }] call skd_fnc_on;
private _get = { ((_this select 0) getVariable ["tre_sys_intercom_broadcasting", []]) param [0, []] param [0, "none"] };
["p1", _get, "==", true, "control: p1 sees the broadcast", 5, [_v]] call skd_fnc_expectOn;
["p2"] call skd_fnc_leave;
["p1", _get, "==", false, "broadcast still on after the broadcaster left", 10, [_v]] call skd_fnc_expectOn;
["p2"] call skd_fnc_join;
