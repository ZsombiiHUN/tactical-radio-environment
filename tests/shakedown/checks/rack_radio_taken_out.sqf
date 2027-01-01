// @check CREW-04 A radio somebody took out of its rack is not active again after re-entering the seat, a mounted one is
// @setups sp
// @tags crew
// @timeout 80

private _v = ["B_MRAP_01_F", AGLToASL [4030, 4000, 0], 0] call skd_fnc_create;
["p1", { call skd_lib_crew; player moveInDriver (_this select 0); true }, [_v]] call skd_fnc_on;
["p1", { count ((_this select 0) call C_mounted) }, ">", 0, "a mounted radio", 20, [_v]] call skd_fnc_expectOn;
(["p1", { ((_this select 0) call C_mounted) select 0 }, [_v]] call skd_fnc_on) params ["_rack", "_radio"];
private _again = { moveOut player; 3 call C_wait; player moveInDriver (_this select 0); 2 call C_wait; toLower ACRE_ACTIVE_RADIO };

["p1", { params ["_v", "_radio"]; isNil { [_v, player, _radio] call tre_sys_rack_fnc_startUsingMountedRadio }; true }, [_v, _radio]] call skd_fnc_on;
["p1", { toLower ACRE_ACTIVE_RADIO }, "==", toLower _radio, "control: rack radio active", 3] call skd_fnc_expectOn;
[["p1", _again, [_v], 15] call skd_fnc_on, "==", toLower _radio, "active radio after re-entering, radio still in the rack"] call skd_fnc_expect;

private _other = ["B_Soldier_F", AGLToASL [4034, 4000, 0], 0] call skd_fnc_create;
["p1", { params ["_rack", "_other"]; removeAllItems _other; _other addBackpack "B_Carryall_khk"; moveOut player; 3 call C_wait; isNil { [_rack, _other] call tre_sys_rack_fnc_unmountRadio }; true }, [_rack, _other], 10] call skd_fnc_on;
[["p1", { [_this select 0] call tre_sys_rack_fnc_getMountedRadio }, [_rack]] call skd_fnc_on, "==", "", "control: the rack is empty"] call skd_fnc_expect;
[["p1", _again, [_v], 15] call skd_fnc_on, "!=", toLower _radio, "active radio after re-entering, radio taken out"] call skd_fnc_expect;
