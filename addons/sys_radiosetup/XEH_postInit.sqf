#include "script_component.hpp"

if (!hasInterface) exitWith {};

// Kept radio setups: once the own inventory scripts of the mission are done
addMissionEventHandler ["EntityRespawned", {
    params ["_unit"];
    [{
        params ["_unit"];
        if (_unit isEqualTo player) then {[] call FUNC(applyKept)};
    }, [_unit], 3] call CBA_fnc_waitAndExecute;
}];
if (didJIP) then {
    [{!isNull player && {ACRE_DATA_SYNCED}}, {
        [LINKFUNC(applyKept), [], 3] call CBA_fnc_waitAndExecute;
    }] call CBA_fnc_waitUntilAndExecute;
};
