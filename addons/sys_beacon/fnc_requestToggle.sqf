#include "script_component.hpp"
// Only the owner of a living player with the item can toggle their own
// personal beacon. Mission-placed beacons stay under mission control.
if (!isServer || {!(_this isEqualTypeArray [objNull, 0, true])}) exitWith {false};
params ["_unit", "_frequency", "_enable"];
if !(_frequency in [121.5, GUARD_MHZ]) exitWith {false};
if (!alive _unit || {!isPlayer _unit} || {isRemoteExecuted && {remoteExecutedOwner != owner _unit}}
    || {lifeState _unit == "INCAPACITATED" || {_unit getVariable ["ACE_isUnconscious", false]}}
    || {diag_tickTime < (_unit getVariable [QGVAR(nextToggle), -1])}
    || {!(BEACON_ITEM in items _unit)}) exitWith {false};

_unit setVariable [QGVAR(nextToggle), diag_tickTime + 0.75];
private _index = GVAR(sources) findIf {(_x select 0) isEqualTo _unit};
if (_index >= 0 && {!(GVAR(sources) select _index select 4)}) exitWith {false};

if ((_index >= 0) == _enable) exitWith {false};
if (_index >= 0) then {
    GVAR(sources) deleteAt _index;
} else {
    GVAR(serial) = GVAR(serial) + 1;
    GVAR(sources) pushBack [_unit, _frequency, BEACON_MW, true, true, GVAR(serial)];
};
publicVariable QGVAR(sources);
true
