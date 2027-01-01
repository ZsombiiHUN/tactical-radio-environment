// @check BEACON-05 Zeus module from a client of a dedicated server: refused without Zeus, then added, heard, changed, dropped out and removed on every machine; a player's own RB-2 is left alone
// @setups server-one
// @tags beacon
// @timeout 120
private _p1 = ["p1"] call skd_fnc_player;
private _heli = ["B_Heli_Light_01_F", AGLToASL [4080, 4000, 0], 0] call skd_fnc_create;
["p1", { !isNull (_this select 0) }, "p1 sees the helicopter", 10, [_heli]] call skd_fnc_waitUntil;
["p1", {
    removeAllWeapons player;
    player addWeapon "TRE_DirectionFinder";
    player selectWeapon "TRE_DirectionFinder";
    tre_sys_beacon_frequency = 243;
    skd_place = {
        params ["_over", "_position"];
        private _logic = (createGroup sideLogic) createUnit ["Logic", _position, [], 0, "CAN_COLLIDE"];
        bis_fnc_curatorObjectPlaced_mouseOver = if (isNull _over) then { [""] } else { ["OBJECT", _over] };
        [_logic] call tre_sys_beacon_fnc_zeusModuleBeacon;
    };
    true
}] call skd_fnc_on;
// Frequencies, power, on, battery settings
private _entry = {
    private _i = tre_sys_beacon_sources findIf { (_x select 0) isEqualTo (_this select 0) };
    if (_i < 0) then { [] } else { ((tre_sys_beacon_sources select _i) select [1, 3]) + [(tre_sys_beacon_sources select _i) select 8] }
};
private _request = { _this remoteExecCall ["tre_sys_beacon_fnc_zeusRequest", 2]; true };

// Not Zeus yet: refused. (A headless client cannot show this, the server takes its calls for its own)
["p1", _request, [_heli, 1, [243], 500, false, 0]] call skd_fnc_on;
uiSleep 2;
["server", _entry, "==", [], "refused: not a Zeus", 3, [_heli]] call skd_fnc_expectOn;

["server", {
    skd_curator = (createGroup sideLogic) createUnit ["ModuleCurator_F", [0, 0, 0], [], 0, "NONE"];
    (_this select 0) assignCurator skd_curator;
    true
}, [_p1]] call skd_fnc_on;
["server", { getAssignedCuratorLogic (_this select 0) isEqualTo skd_curator }, "the server has p1 as Zeus", 15, [_p1]] call skd_fnc_waitUntil;

// On the helicopter: every machine has it, the DF-2 hears it
["p1", { [_this select 0, getPosATL (_this select 0)] call skd_place; true }, [_heli]] call skd_fnc_on;
["all", _entry, "==", [[121.5, 243], 500, true, [false, 0]], "added on every machine", 8, [_heli]] call skd_fnc_expectEach;
["p1", { count tre_sys_beacon_finderLinks }, "==", 1, "the DF-2 hears it", 15] call skd_fnc_expectOn;

// Weak battery: the drop-out reaches everybody
["p1", _request, [_heli, 1, [243], 800, true, 60]] call skd_fnc_on;
["all", _entry, "==", [[243], 800, true, [true, 60]], "changed on every machine", 8, [_heli]] call skd_fnc_expectEach;
private _silent = { (tre_sys_beacon_sources findIf { (_x select 0) isEqualTo (_this select 0) && { _x select 7 } }) >= 0 };
["server", { { _y set [1, 0] } forEach tre_sys_beacon_batteries; true }] call skd_fnc_on;
["all", _silent, "==", true, "dropped out on every machine", 4, [_heli]] call skd_fnc_expectEach;
["p1", { count tre_sys_beacon_finderLinks }, "==", 0, "the DF-2 loses it", 4] call skd_fnc_expectOn;

// Placed on it again: gone everywhere
["p1", { [_this select 0, getPosATL (_this select 0)] call skd_place; true }, [_heli]] call skd_fnc_on;
["all", _entry, "==", [], "removed on every machine", 8, [_heli]] call skd_fnc_expectEach;

// On the ground: an RB-2 this Zeus can move
["p1", { [objNull, [4000, 4020, 0]] call skd_place; true }] call skd_fnc_on;
["all", { tre_sys_beacon_sources apply { typeOf (_x select 0) } }, "==", ["TRE_BeaconStation"], "RB-2 on the ground on every machine", 8] call skd_fnc_expectEach;
["p1", {
    private _station = (tre_sys_beacon_sources param [0, [objNull]]) select 0;
    [round (_station distance2D [4000, 4020, 0]), _station in curatorEditableObjects getAssignedCuratorLogic player]
}, "==", [0, true], "where it was put, and p1 can move it", 8] call skd_fnc_expectOn;
["server", {
    private _station = (tre_sys_beacon_sources select 0) select 0;
    [_station] call tre_api_fnc_removeBeacon;
    deleteVehicle _station;
    true
}] call skd_fnc_on;

// The player's own RB-2: a Zeus cannot change or remove it
["p1", { player addBackpack "B_AssaultPack_rgr"; player addItem "TRE_EmergencyBeacon"; true }] call skd_fnc_on;
["server", { "TRE_EmergencyBeacon" in items (_this select 0) }, "the server knows of the item", 10, [_p1]] call skd_fnc_waitUntil;
["p1", { [1] call tre_sys_beacon_fnc_syncMode; true }] call skd_fnc_on;
private _own = { tre_sys_beacon_sources apply { [(_x select 0) isEqualTo (_this select 0), _x select 3, _x select 4, _x select 6] } };
["all", _own, "==", [[true, true, true, 1]], "p1's own RB-2 is on", 8, [_p1]] call skd_fnc_expectEach;
{ ["p1", _request, [_p1, _x, [243], 900, false, 0]] call skd_fnc_on } forEach [0, 2];
uiSleep 2;
["all", _own, "==", [[true, true, true, 1]], "and stays on", 3, [_p1]] call skd_fnc_expectEach;
