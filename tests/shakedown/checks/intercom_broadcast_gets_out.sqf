// @check CREW-01 An intercom broadcast or held intercom key ends when the player gets out, and only the own broadcast
// @setups sp
// @tags crew
// @timeout 60

private _v = ["B_APC_Wheeled_01_cannon_F", AGLToASL [4030, 4000, 0], 0] call skd_fnc_create;
private _get = { ((_this select 0) getVariable ["tre_sys_intercom_broadcasting", []]) param [0, []] param [0, "none"] };
private _in = {
    ["p1", { player moveInCommander (_this select 0); true }, [_v]] call skd_fnc_on;
    ["p1", { count (vehicle player getVariable ["tre_sys_intercom_intercomNames", []]) }, ">", 0, "intercom ready", 10] call skd_fnc_expectOn;
};
private _out = {
    ["p1", { moveOut player; true }] call skd_fnc_on;
    ["p1", { isNull objectParent player }, "got out", 5] call skd_fnc_waitUntil;
};

call _in;
["p1", { [1] call tre_sys_intercom_fnc_handlePttKeyPress; [0] call tre_sys_intercom_fnc_handlePttKeyPress; true }] call skd_fnc_on;
["p1", _get, "==", true, "control: broadcasting", 3, [_v]] call skd_fnc_expectOn;
["p1", { player getVariable ["tre_sys_intercom_intercomPTT", false] }, "==", true, "control: intercom key held", 3] call skd_fnc_expectOn;
call _out;
["p1", _get, "==", false, "still broadcasting after getting out", 5, [_v]] call skd_fnc_expectOn;
["p1", { player getVariable ["tre_sys_intercom_intercomPTT", false] }, "==", false, "still on the intercom after getting out", 5] call skd_fnc_expectOn;

// Somebody else takes over the broadcast: theirs goes on when the first one gets out
call _in;
private _other = ["B_Soldier_F", AGLToASL [4040, 4000, 0], 0] call skd_fnc_create;
["p1", {
    params ["_v", "_other"];
    [1] call tre_sys_intercom_fnc_handlePttKeyPress;
    _v setVariable ["tre_sys_intercom_broadcasting", (_v getVariable "tre_sys_intercom_broadcasting") apply { [true, _other] }, true];
    true
}, [_v, _other]] call skd_fnc_on;
call _out;
["p1", { tre_sys_intercom_broadcastKey }, "==", false, "own broadcast ended", 5] call skd_fnc_expectOn;
["p1", { ((_this select 0) getVariable "tre_sys_intercom_broadcasting") select 0 }, "==", [true, _other], "the other one's broadcast", 3, [_v]] call skd_fnc_expectOn;
