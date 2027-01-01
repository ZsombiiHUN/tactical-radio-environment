#include "script_component.hpp"
/*
 * Author: TRE
 * Server: hands an operating beacon over from its carrier to the holder on the ground it now lies in. Inventory stays
 * entirely in the engine's hands. Taking it again switches it off.
 *
 * Arguments:
 * 0: Unit that dropped it <OBJECT>
 * 1: Holder on the ground <OBJECT>
 *
 * Return Value:
 * Done <BOOL>
 *
 * Example:
 * [player, _holder] call tre_sys_beacon_fnc_dropBeacon
 *
 * Public: No
 */

if (!isServer || {!(_this isEqualTypeArray [objNull, objNull])}) exitWith {false};
params ["_unit", "_holder"];
if (!isPlayer _unit || {!alive _unit} || {isRemoteExecuted && {remoteExecutedOwner != owner _unit}}
    || {isNull _holder} || {_unit distance _holder > 5}
    || {!(_holder isKindOf "GroundWeaponHolder" || {_holder isKindOf "WeaponHolderSimulated"})}
    || {!(BEACON_ITEM in itemCargo _holder)}
    || {GVAR(sources) findIf {(_x select 0) == _holder} >= 0}) exitWith {false};
private _index = GVAR(sources) findIf {(_x select 0) == _unit && {_x select 4} && {_x select 3}};
if (_index < 0) exitWith {false};
private _entry = GVAR(sources) select _index;
_entry set [0, _holder];
_entry set [4, false];
_holder setVariable [QGVAR(dropped), true, true];
publicVariable QGVAR(sources);
true
