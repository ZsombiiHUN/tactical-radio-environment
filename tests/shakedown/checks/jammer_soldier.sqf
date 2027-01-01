// @check RJ1-02 RJ-1 with two players: jams the other side, spares the own one, works when clients may not add jammers, and stops on death, drop and disconnect
// @setups mp
// @tags jamming
// @timeout 150

private _p1 = ["p1"] call skd_fnc_player;
private _p2 = ["p2"] call skd_fnc_player;
["p2", AGLToASL [4040, 4000, 0], 0] call skd_fnc_place;
["server", { tre_sys_jamming_clientJammers = 2; true }] call skd_fnc_on;     // nobody may add jammers: the item still works
private _give = { player addBackpack "B_AssaultPack_rgr"; player addItem "TRE_SoldierJammer"; "TRE_SoldierJammer" in items player };
private _turn = { { [_x, [0, true]] call tre_sys_jamming_fnc_soldierTurn } forEach _this; true };
private _jams = { (values tre_sys_jamming_globalJammers) apply { [_x select 1, _x select 2] } };
private _level = {
    private _antenna = ["ACRE_100CM_VHF_TNC", player, eyePos player, vectorDir player, [0, 0, 1]];
    (["check", _this select 0, _antenna, side group player] call tre_sys_jamming_fnc_getJammingAt) > -1000
};
["p1", _give, "==", true, "p1 has an RJ-1", 5] call skd_fnc_expectOn;
["server", { "TRE_SoldierJammer" in items (_this select 0) }, "the server knows of the item", 10, [_p1]] call skd_fnc_waitUntil;
["p1", _turn, ["switch", "switch"]] call skd_fnc_on;
[["server", "p1", "p2"], _jams, "==", [[10, [30, 88]]], "one jammer, 10 W on preset 1", 8] call skd_fnc_expectEach;
uiSleep 2;
["p2", _level, "==", false, "p2 is on the same side and spared", 3, [40]] call skd_fnc_expectOn;
["p2", { [player] joinSilent createGroup [east, true]; true }] call skd_fnc_on;
["p2", _level, "==", true, "p2 on the other side is jammed at 40 MHz", 12, [40]] call skd_fnc_expectOn;
["p2", _level, "==", false, "but not at 150 MHz", 12, [150]] call skd_fnc_expectOn;
["p1", _turn, ["preset"]] call skd_fnc_on;
[["server", "p2"], _jams, "==", [[10, [118, 174]]], "preset 2 replaces preset 1", 8] call skd_fnc_expectEach;
["p2", _level, "==", true, "now 150 MHz is jammed", 12, [150]] call skd_fnc_expectOn;

// Nobody uses somebody else's, and nobody without the item
["p2", { [_this select 0, 0] remoteExecCall ["tre_sys_jamming_fnc_soldierRequest", 2]; [player, 1] remoteExecCall ["tre_sys_jamming_fnc_soldierRequest", 2]; true }, [_p1]] call skd_fnc_on;
uiSleep 2;
["server", _jams, "==", [[10, [118, 174]]], "only p1's jammer, still on"] call skd_fnc_expectOn;

// Lost, dead, gone
["p1", { player removeItem "TRE_SoldierJammer"; true }] call skd_fnc_on;
[["server", "p1", "p2"], _jams, "==", [], "stops without the item", 8] call skd_fnc_expectEach;
["p1", { player addItem "TRE_SoldierJammer"; [tre_sys_jamming_soldierSwitch, player getVariable ["tre_sys_jamming_soldierJamming", 0]] }, "==", [0, 0], "switched off when found again", 5] call skd_fnc_expectOn;
["server", { "TRE_SoldierJammer" in items (_this select 0) }, "the server knows of the item", 10, [_p1]] call skd_fnc_waitUntil;
["p1", _turn, ["switch", "switch"]] call skd_fnc_on;
["server", { count tre_sys_jamming_globalJammers }, "==", 1, "on again", 8] call skd_fnc_expectOn;
["p1", { player setDamage 1; true }] call skd_fnc_on;
[["server", "p2"], _jams, "==", [], "stops when p1 dies", 8] call skd_fnc_expectEach;
["p2", _give, "==", true, "p2 has an RJ-1", 5] call skd_fnc_expectOn;
["server", { "TRE_SoldierJammer" in items (_this select 0) }, "the server knows of p2's item", 10, [_p2]] call skd_fnc_waitUntil;
["p2", _turn, ["switch", "switch"]] call skd_fnc_on;
["server", { count tre_sys_jamming_globalJammers }, "==", 1, "p2 jams", 8] call skd_fnc_expectOn;
["p2"] call skd_fnc_leave;
["server", _jams, "==", [], "stops when p2 leaves", 20] call skd_fnc_expectOn;
["p2"] call skd_fnc_join;
