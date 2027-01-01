#include "script_component.hpp"
/*
 * Author: TRE
 * Server: the jammer of a player's RJ-1. Unlike fnc_serverRequest this needs no permission to add jammers, because the
 * player can only choose between the presets of the mission, at the power of the item, and has to carry it.
 *
 * Arguments:
 * 0: Unit that carries it <OBJECT>
 * 1: Preset to jam with, 1 to 5, or 0 to stop <NUMBER>
 *
 * Return Value:
 * Done <BOOL>
 *
 * Example:
 * [player, 1] call tre_sys_jamming_fnc_soldierRequest
 *
 * Public: No
 */

if (!isServer || {!(_this isEqualTypeArray [objNull, 0])}) exitWith { false };
params ["_unit", "_preset"];

if !(_preset in [0, 1, 2, 3, 4, 5]) exitWith { false };
if (!isPlayer _unit || {isRemoteExecuted && {remoteExecutedOwner != owner _unit}}) exitWith { false };
if (diag_tickTime < (_unit getVariable [QGVAR(soldierNext), -1])) exitWith { false };
_unit setVariable [QGVAR(soldierNext), diag_tickTime + 0.3];

private _ids = (keys GVAR(soldierJammers)) select { (GVAR(soldierJammers) get _x) isEqualTo _unit };
private _band = if (_preset > 0) then { [_preset] call FUNC(soldierBand) } else { [] };
if (_preset > 0 && {
    _band isEqualTo [] || {!alive _unit} || {!(SOLDIER_ITEM in items _unit)}
    || {lifeState _unit == "INCAPACITATED"} || {_unit getVariable ["ACE_isUnconscious", false]}
}) exitWith { false };
if (_preset == 0 && {_ids isEqualTo []}) exitWith { false };

// A new ID for every change, so nobody mixes up the levels of two bands
{
    GVAR(globalJammers) deleteAt _x;
    GVAR(owners) deleteAt _x;
    GVAR(soldierJammers) deleteAt _x;
} forEach _ids;
if (_preset > 0) then {
    GVAR(nextId) = GVAR(nextId) + 1;
    private _id = format ["tre_jammer_%1_%2_%3%4", SERVER_OWNER, GVAR(nextId), floor random 1e6, floor random 1e6];
    GVAR(globalJammers) set [_id, [_unit, SOLDIER_POWER, _band, [side group _unit], true, 0, true]];
    GVAR(owners) set [_id, SERVER_OWNER];
    GVAR(soldierJammers) set [_id, _unit];
};
_unit setVariable [QGVAR(soldierJamming), _preset, true];
publicVariable QGVAR(globalJammers);
GVAR(version) = GVAR(version) + 1;
TRACE_2("RJ-1",_unit,_preset);

true
