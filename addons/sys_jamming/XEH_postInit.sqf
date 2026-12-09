#include "script_component.hpp"

[FUNC(cleanup), CLEANUP_INTERVAL] call CBA_fnc_addPerFrameHandler;

// The server's list of jammers changed (headless clients compute jamming for their AI too)
QGVAR(globalJammers) addPublicVariableEventHandler {
    GVAR(version) = GVAR(version) + 1;
};

if (!hasInterface) exitWith {};

[{
    [FUNC(noisePFH), NOISE_INTERVAL] call CBA_fnc_addPerFrameHandler;
}, [], 1] call CBA_fnc_waitAndExecute;
