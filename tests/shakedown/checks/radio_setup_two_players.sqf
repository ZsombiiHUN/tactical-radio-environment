// @check RSETUP-04 Zeus radio setup with two players: a channel per group, leaders and members, one player picked by hand, the radio check of another player, and a kept setup for a player who joins late
// @setups mp
// @tags radios zeus join
// @timeout 220
private _p1 = ["p1"] call skd_fnc_player;
private _p2 = ["p2"] call skd_fnc_player;
private _prepare = {
    skd_radios = {
        private _all = ((items player) select { "_id_" in toLower _x }) apply { [_x] call tre_sys_radiosetup_fnc_radioText };
        _all sort true;
        _all
    };
    // Fills the window and applies it, for the entry of "Who" whose kind is given
    skd_apply = {
        params ["_rows", "_mode", "_keep", "_kind", ["_picked", objNull]];
        [objNull] call tre_sys_radiosetup_fnc_openSetup;
        private _display = uiNamespace getVariable "tre_sys_radiosetup_setupDisplay";
        private _index = (_display getVariable "tre_sys_radiosetup_scopes") findIf { (_x select 0) == _kind };
        (_display displayCtrl 101) lbSetCurSel _index;
        if (!isNull _picked) then {
            private _list = _display displayCtrl 102;
            for "_i" from 0 to (lbSize _list) - 1 do { _list lbSetSelected [_i, (name _picked) in (_list lbText _i)] };
            [false] call tre_sys_radiosetup_fnc_fillPlayers;
        };
        [[_rows, _mode, _keep, true, true]] call tre_sys_radiosetup_fnc_writeSetup;
        private _chosen = (_display getVariable "tre_sys_radiosetup_chosen") apply { name _x };
        [] call tre_sys_radiosetup_fnc_applyClicked;
        _chosen
    };
    { player removeItem _x } forEach (items player);
    removeBackpack player;
    player addBackpack "B_Carryall_mcamo";
    true
};
{ [_x, { missionNamespace getVariable ["ACRE_DATA_SYNCED", false] }, _x + " has the radio data", 40] call skd_fnc_waitUntil; [_x, _prepare] call skd_fnc_on } forEach ["p1", "p2"];
private _radios = { call skd_radios };
["server", {
    params ["_p1", "_p2"];
    ["forget", []] call tre_sys_radiosetup_fnc_serverRequest;
    private _bravo = createGroup [west, true];
    private _alpha = createGroup [west, true];
    [_p1] joinSilent _alpha;
    [_p2] joinSilent _bravo;
    _alpha setGroupIdGlobal ["Alpha"];
    _bravo setGroupIdGlobal ["Bravo"];
    skd_curator = (createGroup sideLogic) createUnit ["ModuleCurator_F", [0, 0, 0], [], 0, "NONE"];
    _p1 assignCurator skd_curator;
    true
}, [_p1, _p2]] call skd_fnc_on;
["server", { getAssignedCuratorLogic (_this select 0) isEqualTo skd_curator }, "the server has p1 as Zeus", 15, [_p1]] call skd_fnc_waitUntil;
["p1", { [groupId group (_this select 0), groupId group (_this select 1)] isEqualTo ["Alpha", "Bravo"] }, "p1 sees the groups", 10, [_p1, _p2]] call skd_fnc_waitUntil;

// The other player is not a Zeus
["p2", { [[["ACRE_PRC152", 9, 0, -2, "", false]], 2, false, "all"] call skd_apply; true }] call skd_fnc_on;
uiSleep 3;
["p1", _radios, "==", [], "p2 is no Zeus: nothing for p1", 1] call skd_fnc_expectOn;
["p2", _radios, "==", [], "p2 is no Zeus: nothing for p2", 1] call skd_fnc_expectOn;

// Each group its own channel
["p1", { count ([[["ACRE_PRC343", [1, 1], 0, -2, "", true], ["ACRE_PRC152", 5, 0, -2, "HIGHER", false]], 0, false, "all"] call skd_apply) }, "==", 2, "both players are chosen", 1] call skd_fnc_expectOn;
["p1", _radios, "==", ["AN/PRC-152: 05 - HIGHER", "AN/PRC-343: Block 1 - Channel 1"], "Alpha has channel 1", 15] call skd_fnc_expectOn;
["p2", _radios, "==", ["AN/PRC-152: 05 - HIGHER", "AN/PRC-343: Block 1 - Channel 2"], "Bravo has channel 2", 15] call skd_fnc_expectOn;

// The radio check shows the Zeus the radios of the other player
["p1", {
    private _logic = (createGroup sideLogic) createUnit ["Logic", [0, 0, 0], [], 0, "NONE"];
    bis_fnc_curatorObjectPlaced_mouseOver = ["OBJECT", _this select 0];
    [_logic] call tre_sys_radiosetup_fnc_moduleRadioCheck;
    true
}, [_p2]] call skd_fnc_on;
["p1", {
    private _all = ((tre_sys_radiosetup_checks getOrDefault [netId (_this select 0), []]) param [0, []]) apply { _x select 0 };
    _all sort true;
    _all
}, "==", ["AN/PRC-152: 05 - HIGHER", "AN/PRC-343: Block 1 - Channel 2"], "radio check of p2", 8, [_p2]] call skd_fnc_expectOn;

// One player picked by hand from the list of everybody. Players are told apart by their Steam ID, and both games of this
// test run on one account: that p1 keeps the channel can only be seen with two accounts
["p1", { [[["ACRE_PRC152", 8, 0, -2, "", false]], 1, false, "all", _this select 0] call skd_apply }, "==", ["p2"], "only p2 is picked", 1, [_p2]] call skd_fnc_expectOn;
["p2", _radios, "==", ["AN/PRC-152: 08 - FMLOSVOC08", "AN/PRC-343: Block 1 - Channel 2"], "p2 is tuned", 15] call skd_fnc_expectOn;

// One group: its leader gets another radio than its member
["server", { params ["_p1", "_p2"]; [_p2] joinSilent group _p1; (group _p1) selectLeader _p1; true }, [_p1, _p2]] call skd_fnc_on;
{ [_x, { params ["_p1", "_p2"]; group _p1 isEqualTo group _p2 && { leader _p2 isEqualTo _p1 } }, _x + " sees one group", 10, [_p1, _p2]] call skd_fnc_waitUntil } forEach ["server", "p1", "p2"];
["p1", { [[["ACRE_PRC152", 3, 1, -2, "", false], ["ACRE_PRC343", [4, 2], 2, -2, "", false]], 2, true, "side"] call skd_apply; true }] call skd_fnc_on;
["p1", _radios, "==", ["AN/PRC-152: 03 - FMLOSVOC03"], "the leader", 15] call skd_fnc_expectOn;
["p2", _radios, "==", ["AN/PRC-343: Block 2 - Channel 4"], "the member", 15] call skd_fnc_expectOn;

// A player who joins late gets what is kept for the side
["p2"] call skd_fnc_leave;
["p1", { [[["ACRE_PRC343", [7, 3], 0, -2, "", false]], 2, true, "side"] call skd_apply; true }] call skd_fnc_on;
["p1", _radios, "==", ["AN/PRC-343: Block 3 - Channel 7"], "p1 without p2", 15] call skd_fnc_expectOn;
["p2"] call skd_fnc_join;
["p2", { missionNamespace getVariable ["ACRE_DATA_SYNCED", false] }, "p2 has the radio data again", 40] call skd_fnc_waitUntil;
["p2", { [didJIP, side group player isEqualTo west, count tre_sys_radiosetup_keptSetups] }, "==", [true, true, 1], "p2 joined late and knows the kept setup", 5] call skd_fnc_expectOn;
["p2", { ((items player) select { "_id_" in toLower _x }) apply { [_x] call tre_sys_radiosetup_fnc_radioText } }, "==", ["AN/PRC-343: Block 3 - Channel 7"], "the late player has the kept radio", 25] call skd_fnc_expectOn;
["server", { ["forget", []] call tre_sys_radiosetup_fnc_serverRequest }] call skd_fnc_on;
