// @check BEACON-02 RB-2 with two players: 406 tells only the own side, 2-BCN and 3-BCN can be tracked on both frequencies, a roof holds the message back, it stops when dropped or dead
// @setups mp
// @tags beacon
// @timeout 150

// Short delay, so the check does not wait a minute
["server", { tre_sys_beacon_satelliteDelay = 2; true }] call skd_fnc_on;
private _p1 = ["p1"] call skd_fnc_player;
private _p2 = ["p2"] call skd_fnc_player;
["p2", AGLToASL [4150, 4000, 0], 0] call skd_fnc_place;
["p1", { player addBackpack "B_AssaultPack_rgr"; { player addItem _x } forEach ["TRE_EmergencyBeacon"]; true }] call skd_fnc_on;
["p2", { player addBackpack "B_AssaultPack_rgr"; player addItem "TRE_DirectionFinder"; true }] call skd_fnc_on;
private _mode = {
    private _i = tre_sys_beacon_sources findIf { (_x select 0) == (_this select 0) };
    if (_i < 0) then { [0, []] } else { [tre_sys_beacon_sources select _i select 6, tre_sys_beacon_sources select _i select 1] }
};
private _markers = { { "tre_sys_beacon_alert" in _x } count allMapMarkers };
["p1", { "TRE_EmergencyBeacon" in items player }, "==", true, "p1 has an RB-2", 5] call skd_fnc_expectOn;
["server", { "TRE_EmergencyBeacon" in items (_this select 0) }, "the server knows of the item", 10, [_p1]] call skd_fnc_waitUntil;

// 406 only: same side gets the position, no frequency to track
["p1", { [2] call tre_sys_beacon_fnc_syncMode; true }] call skd_fnc_on;
[["server", "p1", "p2"], _mode, "==", [2, []], "mode 406", 8, [_p1]] call skd_fnc_expectEach;
["p2", _markers, "==", 1, "p2, same side, has the position on the map", 8] call skd_fnc_expectOn;
["p2", { private _m = allMapMarkers select { "tre_sys_beacon_alert" in _x } select 0; (getMarkerPos _m) distance2D (_this select 0) }, "<", 5, "distance of the mark to the beacon", 3, [_p1]] call skd_fnc_expectOn;

// The other side hears nothing of a new beacon
["p2", { [player] joinSilent createGroup [east, true]; true }] call skd_fnc_on;
["server", { side group (_this select 0) == east }, "p2 is on the other side", 10, [_p2]] call skd_fnc_waitUntil;
["p1", { [0] call tre_sys_beacon_fnc_syncMode; true }] call skd_fnc_on;
[["server", "p1", "p2"], _mode, "==", [0, []], "switched off", 8, [_p1]] call skd_fnc_expectEach;
private _before = ["p1", "p2"] apply { [_x, _markers] call skd_fnc_on };
["p1", { [3] call tre_sys_beacon_fnc_syncMode; true }] call skd_fnc_on;
[["server", "p1", "p2"], _mode, "==", [3, [121.5, 243]], "mode 3-BCN", 8, [_p1]] call skd_fnc_expectEach;
["p1", _markers, "==", (_before select 0) + 1, "the own side has the new position", 8] call skd_fnc_expectOn;
["p2", _markers, "==", _before select 1, "the other side has no new mark"] call skd_fnc_expectOn;

// ... but can track it on both frequencies
{
    ["p2", { if (tre_sys_beacon_receiverActive) then { [] call tre_sys_beacon_fnc_toggleReceiver }; _this call tre_sys_beacon_fnc_toggleReceiver }, [_x]] call skd_fnc_on;
    ["p2", { count tre_sys_beacon_links }, "==", 1, format ["p2's tracker finds it on %1 MHz", _x], 15] call skd_fnc_expectOn;
} forEach [121.5, 243];
// 406 only again: nothing to track
["p1", { [2] call tre_sys_beacon_fnc_syncMode; true }] call skd_fnc_on;
["p2", { count tre_sys_beacon_links }, "==", 0, "p2's tracker finds nothing in mode 406", 10] call skd_fnc_expectOn;

// Nobody turns the knob of somebody else
["p2", { [_this select 0, 0] remoteExecCall ["tre_sys_beacon_fnc_requestMode", 2]; true }, [_p1]] call skd_fnc_on;
uiSleep 2;
["server", _mode, "==", [2, []], "p2 cannot switch p1's beacon off", 3, [_p1]] call skd_fnc_expectOn;

// Under a roof the message waits
["p1", { [0] call tre_sys_beacon_fnc_syncMode; true }] call skd_fnc_on;
["server", _mode, "==", [0, []], "switched off again", 8, [_p1]] call skd_fnc_expectOn;
private _hangar = ["Land_Hangar_F", AGLToASL [4000, 4200, 0], 0] call skd_fnc_create;
["p1", AGLToASL [4000, 4200, 0], 0] call skd_fnc_place;
["server", { [_this select 0] call tre_sys_beacon_fnc_skyView }, "==", false, "no view of the sky in the hangar", 8, [_p1]] call skd_fnc_expectOn;
_before = ["p1", _markers] call skd_fnc_on;
["p1", { [2] call tre_sys_beacon_fnc_syncMode; true }] call skd_fnc_on;
["server", _mode, "==", [2, []], "on in the hangar", 8, [_p1]] call skd_fnc_expectOn;
uiSleep 4;
["p1", _markers, "==", _before, "no message from inside"] call skd_fnc_expectOn;
["p1", AGLToASL [4000, 4100, 0], 0] call skd_fnc_place;
["p1", _markers, "==", _before + 1, "the message goes out under the open sky", 8] call skd_fnc_expectOn;

// Left on the ground it goes on, the knob of the player is back at OFF. Then he dies with a second one
["p1", { [3] call tre_sys_beacon_fnc_syncMode; true }] call skd_fnc_on;
["server", _mode, "==", [3, [121.5, 243]], "3-BCN before it is dropped", 8, [_p1]] call skd_fnc_expectOn;
["p1", { tre_sys_beacon_transmitting && {!isNull ([] call tre_sys_beacon_fnc_deploy)} }, "==", true, "left on the ground", 8] call skd_fnc_expectOn;
["server", { tre_sys_beacon_sources apply { [(_x select 0) isKindOf "GroundWeaponHolder", _x select 4, _x select 6] } }, "==", [[true, false, 3]], "it goes on sending from the ground", 8] call skd_fnc_expectOn;
["p1", { tre_sys_beacon_mode }, "==", 0, "knob of the player", 5] call skd_fnc_expectOn;
["p1", { player addItem "TRE_EmergencyBeacon"; true }] call skd_fnc_on;
["server", { "TRE_EmergencyBeacon" in items (_this select 0) }, "the server knows of the second item", 10, [_p1]] call skd_fnc_waitUntil;
["p1", { [1] call tre_sys_beacon_fnc_syncMode; true }] call skd_fnc_on;
["server", { count tre_sys_beacon_sources }, "==", 2, "two beacons", 8] call skd_fnc_expectOn;
["p1", { player setDamage 1; true }] call skd_fnc_on;
[["server", "p2"], { count tre_sys_beacon_sources }, "==", 1, "the dead player's beacon stops", 8] call skd_fnc_expectEach;
