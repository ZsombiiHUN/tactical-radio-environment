#include "script_component.hpp"

ADDON = false;

PREP_RECOMPILE_START;
#include "XEH_PREP.hpp"
PREP_RECOMPILE_END;

#include "initSettings.inc.sqf"

if (hasInterface) then {
    GVAR(initializedAntennas) = [];
    GVAR(mastGhost) = objNull;
};

if (isServer) then {
    GVAR(gsaPFH) = [] call CBA_fnc_hashCreate;
    [QGVAR(disconnectGsa), LINKFUNC(disconnectServer)] call CBA_fnc_addEventHandler;
    [QGVAR(connectGsa), LINKFUNC(connectServer)] call CBA_fnc_addEventHandler;
    [QGVAR(packMast), LINKFUNC(packMastServer)] call CBA_fnc_addEventHandler;
    [QGVAR(pickUpGsa), LINKFUNC(pickUpServer)] call CBA_fnc_addEventHandler;
    [QGVAR(changeMast), LINKFUNC(handleMastServer)] call CBA_fnc_addEventHandler;
};

[QGVAR(receiveItem), LINKFUNC(receiveItem)] call CBA_fnc_addEventHandler;
[QGVAR(receiveMast), LINKFUNC(receiveMast)] call CBA_fnc_addEventHandler;

ADDON = true;
