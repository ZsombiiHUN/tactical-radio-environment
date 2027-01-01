// @check MENU-02 A changed ear is not sent again by the other players
// @setups mp
// @tags radios menus
// @timeout 120
["server", { count (missionNamespace getVariable ["tre_sys_data_syncedClients", []]) }, ">=", 2, "clients with radio data", 40] call skd_fnc_expectOn;
["clients", { call skd_lib_radio; true }] call skd_fnc_onEach;
private _id = ["p1", { "ACRE_PRC152" call T_give }, [], 20] call skd_fnc_on;
["p2", { [_this select 0] call tre_sys_data_fnc_isRadioInitialized }, "==", true, "p2 knows the radio", 15, [_id]] call skd_fnc_expectOn;
["p2", { R_id = toLower (_this select 0); R_echo = []; R_h = addMissionEventHandler ["EachFrame", { { if (toLower (_x select 1) == R_id) then { R_echo pushBackUnique [_x select 2, _x select 3] } } forEach tre_sys_data_eventQueue }]; true }, [_id]] call skd_fnc_on;
private _ear = { [_this select 0, "getSpatial"] call tre_sys_data_fnc_dataEvent };
["p1", { [_this select 0, "setSpatial", -1] call tre_sys_data_fnc_dataEvent; true }, [_id]] call skd_fnc_on;
["p2", _ear, "==", -1, "control: p2 gets the left ear", 12, [_id]] call skd_fnc_expectOn;
["p1", { [_this select 0, "setSpatial", 1] call tre_sys_data_fnc_dataEvent; true }, [_id]] call skd_fnc_on;
private _flip = ["p1", { params ["_id"]; private _t = diag_tickTime; private _seen = []; waitUntil { private _v = [_id, "getSpatial"] call tre_sys_data_fnc_dataEvent; if (_seen isEqualTo [] || {(_seen select -1 select 1) != _v}) then { _seen pushBack [round (10 * (diag_tickTime - _t)) / 10, _v] }; diag_tickTime > _t + 14 }; _seen }, [_id], 20] call skd_fnc_on;
private _echo = ["p2", { removeMissionEventHandler ["EachFrame", R_h]; R_echo }] call skd_fnc_on;
["p1's ear after choosing the right one: [seconds, ear]; what p2 queued for sending", [_flip, _echo]] call skd_fnc_evidence;
[[_flip apply { _x select 1 }, _echo], "==", [[1], []], "p1's ear over 14 s; messages p2 sent for p1's radio"] call skd_fnc_expect;
