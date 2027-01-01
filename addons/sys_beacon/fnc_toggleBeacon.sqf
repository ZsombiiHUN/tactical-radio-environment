#include "script_component.hpp"

if (!hasInterface || {!alive player} || {ACRE_IS_SPECTATOR} || {IS_MUTED(player)} || {!(BEACON_ITEM in items player)}) exitWith {false};
params [["_enable", !GVAR(transmitting), [true]]];
if (isServer) then {
    [player, GVAR(txFrequency), _enable] call FUNC(requestToggle);
} else {
    [player, GVAR(txFrequency), _enable] remoteExecCall [QFUNC(requestToggle), 2];
};
true
