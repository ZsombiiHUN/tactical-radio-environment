#include "script_component.hpp"
/*
 * Author: TRE
 * Server: the mode knob of a personal beacon. Only the owner of a living player with the item can turn their own.
 * Mission-placed beacons stay under mission control.
 *
 * Arguments:
 * 0: Unit that carries it <OBJECT>
 * 1: Position of the mode knob, 0 to 3 <NUMBER>
 *
 * Return Value:
 * Done <BOOL>
 *
 * Example:
 * [player, 1] call tre_sys_beacon_fnc_requestMode
 *
 * Public: No
 */

if (!isServer || {!(_this isEqualTypeArray [objNull, 0])}) exitWith {false};
params ["_unit", "_mode"];
if !(_mode in [MODE_OFF, MODE_2BCN, MODE_406, MODE_3BCN]) exitWith {false};
if (!alive _unit || {!isPlayer _unit} || {isRemoteExecuted && {remoteExecutedOwner != owner _unit}}
    || {lifeState _unit == "INCAPACITATED" || {_unit getVariable ["ACE_isUnconscious", false]}}
    || {diag_tickTime < (_unit getVariable [QGVAR(nextToggle), -1])}
    || {!(BEACON_ITEM in items _unit)}) exitWith {false};
_unit setVariable [QGVAR(nextToggle), diag_tickTime + 0.3];

private _index = GVAR(sources) findIf {(_x select 0) isEqualTo _unit};
if (_index >= 0 && {!(GVAR(sources) select _index select 4)}) exitWith {false};
private _old = if (_index < 0) then { MODE_OFF } else { GVAR(sources) select _index select 6 };
if (_old == _mode) exitWith {false};

private _frequencies = [[], HOMING_MHZ] select SENDS_HOMING(_mode);
if (_mode == MODE_OFF) then {
    GVAR(sources) deleteAt _index;
} else {
    if (_index < 0) then {
        GVAR(serial) = GVAR(serial) + 1;
        _index = GVAR(sources) pushBack [_unit, _frequencies, BEACON_MW, true, true, GVAR(serial), _mode, false, [false, 0]];
    } else {
        private _entry = GVAR(sources) select _index;
        _entry set [1, _frequencies];
        _entry set [6, _mode];
    };
    // The satellites need a while to work out where a new beacon is. Turning on between 406 and 3-BCN does not restart that
    if (SENDS_406(_mode) && {!SENDS_406(_old)}) then {
        GVAR(alerts) set [GVAR(sources) select _index select 5, [side group _unit, name _unit, diag_tickTime + GVAR(satelliteDelay)]];
    };
};
publicVariable QGVAR(sources);
true
