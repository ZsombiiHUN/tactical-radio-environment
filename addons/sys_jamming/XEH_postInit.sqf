#include "script_component.hpp"

if (isServer) then {
    [FUNC(serverCleanup), CLEANUP_INTERVAL] call CBA_fnc_addPerFrameHandler;
};

if (!hasInterface) exitWith {};

// The server's list of jammers changed
QGVAR(globalJammers) addPublicVariableEventHandler {
    GVAR(version) = GVAR(version) + 1;
};

[{
    [FUNC(noisePFH), NOISE_INTERVAL] call CBA_fnc_addPerFrameHandler;
}, [], 1] call CBA_fnc_waitAndExecute;
