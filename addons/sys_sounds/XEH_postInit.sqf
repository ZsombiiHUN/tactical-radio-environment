#include "script_component.hpp"

if (!hasInterface) exitWith {};

["handleLoadedSound", FUNC(handleLoadedSound)] call EFUNC(sys_rpc,addProcedure);

// A restarted plugin has lost any custom sounds uploaded during this mission.
["handleSoundError", {
    params ["_id"];
    if (_id in GVAR(loadedSounds)) then {
        GVAR(loadedSounds) deleteAt (GVAR(loadedSounds) find _id);
        [_id, nil, true] call FUNC(loadSound);
    };
}] call EFUNC(sys_rpc,addProcedure);
