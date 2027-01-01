#include "script_component.hpp"
// Server only. Example: [wreck, false] call tre_api_fnc_setBeaconState
if (!isServer || {isRemoteExecuted && {remoteExecutedOwner != 2}}) exitWith {false};
if !(_this isEqualTypeArray [objNull, true]) exitWith {false};
params ["_source", "_enabled"];
if (isNull _source) exitWith {false};
private _index = GVAR(sources) findIf {(_x select 0) isEqualTo _source};
if (_index < 0) exitWith {false};

private _entry = GVAR(sources) select _index;
if ((_entry select 3) != _enabled) then {
    _entry set [3, _enabled];
    publicVariable QGVAR(sources);
};
true
