#include "script_component.hpp"
/*
 * Author: TRE
 * Server, once a second: an RJ-1 stops when its carrier died, left, or no longer has it.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * None
 *
 * Example:
 * [] call tre_sys_jamming_fnc_soldierWatch
 *
 * Public: No
 */

if (count GVAR(soldierJammers) == 0) exitWith {};

private _gone = (keys GVAR(soldierJammers)) select {
    private _unit = GVAR(soldierJammers) get _x;
    !alive _unit || {!isPlayer _unit} || {!(SOLDIER_ITEM in items _unit)}
};
if (_gone isEqualTo []) exitWith {};

{
    private _unit = GVAR(soldierJammers) get _x;
    if (!isNull _unit) then {
        _unit setVariable [QGVAR(soldierJamming), 0, true];
    };
    GVAR(globalJammers) deleteAt _x;
    GVAR(owners) deleteAt _x;
    GVAR(soldierJammers) deleteAt _x;
} forEach _gone;
publicVariable QGVAR(globalJammers);
GVAR(version) = GVAR(version) + 1;
