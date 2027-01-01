#include "script_component.hpp"
/*
 * Author: TRE
 * Leaves the active RB-2 of the player on the ground in front of them, in a holder of its own, so that a second beacon put
 * on the same pile is not switched on with it. Never replaces the player's gear.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * The holder, objNull when there is no room <OBJECT>
 *
 * Example:
 * [] call tre_sys_beacon_fnc_deploy
 *
 * Public: No
 */

if (!hasInterface || {!alive player} || {!isNull objectParent player} || {IS_MUTED(player)}
    || {ACRE_IS_SPECTATOR} || {!(BEACON_ITEM in items player)}
    || {GVAR(sources) findIf {(_x select 0) == player && {_x select 3} && {_x select 4}} < 0}) exitWith {objNull};
private _pos = player getPos [0.85, getDir player];
_pos set [2, (getPosATL player) select 2];
private _top = (ATLToASL _pos) vectorAdd [0,0,0.55];
if (lineIntersects [eyePos player, _top, player]) exitWith {objNull};
private _ground = lineIntersectsSurfaces [_top, _top vectorAdd [0,0,-1.7], player, objNull, true, 1, "GEOM"];
if (_ground isEqualTo []) exitWith {objNull};
_pos = ASLToATL ((_ground select 0) select 0);

private _holder = createVehicle ["GroundWeaponHolder", _pos, [], 0, "CAN_COLLIDE"];
if (isNull _holder) exitWith {objNull};
_holder setPosATL _pos;
_holder setDir getDir player;
private _before = { _x == BEACON_ITEM } count items player;
player removeItem BEACON_ITEM;
if (({ _x == BEACON_ITEM } count items player) == _before) exitWith {deleteVehicle _holder; objNull};
_holder addItemCargoGlobal [BEACON_ITEM, 1];
if !(BEACON_ITEM in itemCargo _holder) exitWith {
    player addItem BEACON_ITEM;
    deleteVehicle _holder;
    objNull
};

if (isServer) then {
    [player, _holder] call FUNC(dropBeacon);
} else {
    [player, _holder] remoteExecCall [QFUNC(dropBeacon), 2];
};
_holder
