#include "script_component.hpp"
/*
 * Author: TRE
 * Server: a Zeus adds, changes or removes a beacon (fnc_zeusModuleBeacon). Taken only from a Zeus, a logged-in admin or
 * the server itself, and every value is checked again. A player's own RB-2 is left alone.
 *
 * Arguments:
 * 0: Object, or a position ASL for a new RB-2 on the ground <OBJECT, ARRAY>
 * 1: 0 off, 1 on, 2 remove <NUMBER>
 * 2: One to four frequencies, 30 to 512 MHz <ARRAY>
 * 3: Power, 1 to 5000 mW <NUMBER>
 * 4: Weak battery <BOOL>
 * 5: Battery life in minutes, 0 for no end <NUMBER>
 *
 * Return Value:
 * Accepted, the change follows in the next frame <BOOL>
 *
 * Example:
 * [wreck, 1, [121.5, 243], 500, true, 30] call tre_sys_beacon_fnc_zeusRequest
 *
 * Public: No
 */

if (!isServer) exitWith {false};
private _sender = [2, remoteExecutedOwner] select isRemoteExecuted;
if !([_sender, ""] call EFUNC(sys_jamming,serverMayChange)) exitWith {
    WARNING_1("beacon request from client %1 refused: not a Zeus or an admin",_sender);
    false
};
if (!(_this isEqualTypeArray [objNull, 0, [], 0, true, 0]) && {!(_this isEqualTypeArray [[], 0, [], 0, true, 0])}) exitWith {false};
params ["_target", "_state", "", "", "", "_minutes"];
if (!(_state in [ZEUS_OFF, ZEUS_ON, ZEUS_REMOVE]) || {!finite _minutes} || {_minutes < 0} || {_minutes > BATTERY_MAX}) exitWith {false};
if (_target isEqualType [] && {!(_target isEqualTypeArray [0, 0, 0]) || {_target findIf {!finite _x} >= 0}}) exitWith {false};

// The functions missions call refuse remote calls: go on outside of this one
[{
    params ["_target", "_state", "_frequencies", "_power", "_weak", "_minutes", "_sender"];
    if (_state == ZEUS_REMOVE) exitWith {
        if (_target isEqualType objNull && {GVAR(sources) findIf {(_x select 0) isEqualTo _target && {_x select 4}} < 0}) then {
            [_target] call EFUNC(api,removeBeacon);
        };
    };
    private _placed = _target isEqualType [];
    if (_placed) then {
        private _position = _target;
        _target = createVehicle ["TRE_BeaconStation", ASLToATL _position, [], 0, "CAN_COLLIDE"];
        _target setPosASL _position;
    };
    private _index = GVAR(sources) findIf {(_x select 0) isEqualTo _target};
    if (_index >= 0 && {GVAR(sources) select _index select 4}) exitWith {};
    private _battery = [false, 0];
    private _was = false;
    if (_index >= 0) then {
        _battery = GVAR(sources) select _index select 8;
        _was = GVAR(sources) select _index select 3;
    };
    if !([_target, _frequencies, _power, _state == ZEUS_ON, _index >= 0] call FUNC(register)) exitWith {
        if (_placed) then { deleteVehicle _target };
    };
    // Other settings leave a running battery as it is
    private _id = GVAR(sources) select (GVAR(sources) findIf {(_x select 0) isEqualTo _target}) select 5;
    private _empty = _minutes > 0 && {!_was} && {!(_id in GVAR(batteries))};
    if (_battery isNotEqualTo [_weak, _minutes] || _empty) then {
        [_target, _weak, _minutes] call EFUNC(api,setBeaconBattery);
    };
    if (_placed) then {
        // In singleplayer nobody has an owner ID
        private _player = if (_sender == 2 && hasInterface) then { player } else { allPlayers param [allPlayers findIf {owner _x == _sender}, objNull] };
        private _curator = getAssignedCuratorLogic _player;
        if (!isNull _curator) then { _curator addCuratorEditableObjects [[_target], false] };
    };
}, _this + [_sender]] call CBA_fnc_execNextFrame;
true
