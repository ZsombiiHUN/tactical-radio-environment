// @check CREW-03 A lent radio is free again after the borrower leaves the server
// @setups mp
// @tags crew
// @timeout 200

["server", { count (missionNamespace getVariable ["tre_sys_data_syncedClients", []]) }, ">=", 2, "clients with radio data", 40] call skd_fnc_expectOn;
["clients", { call skd_lib_crew; true }] call skd_fnc_onEach;
private _id = ["p1", { "ACRE_PRC152" call C_give }, [], 20] call skd_fnc_on;
["p2", { [_this select 0] call tre_sys_data_fnc_isRadioInitialized }, "==", true, "p2 knows the radio", 15, [_id]] call skd_fnc_expectOn;
["p2", { params ["_pos"]; player setPosASL (_pos vectorAdd [1, 0, 0]); true }, [["p1", { getPosASL player }] call skd_fnc_on]] call skd_fnc_on;
["p1", { [_this select 0, true] call tre_sys_external_fnc_allowExternalUse; true }, [_id]] call skd_fnc_on;
["p2", { 6 call C_wait; true }, [], 15] call skd_fnc_on;
["p2", { isNil { [_this select 0, player] call tre_sys_external_fnc_startUsingExternalRadio }; true }, [_id]] call skd_fnc_on;
private _used = { [[_this select 0] call tre_sys_external_fnc_isExternalRadioUsed, (_this select 0) in (ACRE_EXTERNALLY_USED_PERSONAL_RADIOS apply { toLower _x })] };
["p1", _used, "==", [true, true], "control: lent out", 12, [_id]] call skd_fnc_expectOn;
["p2"] call skd_fnc_leave;
["p1", _used, "==", [false, false], "[used externally, blocked for its owner] after the borrower left", 20, [_id]] call skd_fnc_expectOn;
["p2"] call skd_fnc_join;
