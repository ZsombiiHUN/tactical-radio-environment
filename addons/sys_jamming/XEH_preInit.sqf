#include "script_component.hpp"

ADDON = false;

PREP_RECOMPILE_START;
#include "XEH_PREP.hpp"
PREP_RECOMPILE_END;

#include "initSettings.inc.sqf"

// Jammers of this machine only (fnc_addJammer with global false), and everyone's (kept by the server, published)
GVAR(localJammers) = createHashMap;
// A joining player may already have the server's list
if (isNil QGVAR(globalJammers)) then {
    GVAR(globalJammers) = createHashMap;
};
GVAR(nextId) = 0;
// Goes up whenever a jammer changes, so cached jamming levels are recomputed
GVAR(version) = 0;

// Receiving radio ID -> [frequency, level (dBm), time, position, version, running, sum (mW), round]
GVAR(jamCache) = createHashMap;
GVAR(jamRound) = 0;
// Radios playing receiver noise -> true
GVAR(noisyRadios) = createHashMap;

if (isServer) then {
    [QGVAR(setJammer), LINKFUNC(serverSetJammer)] call CBA_fnc_addEventHandler;
};

ADDON = true;
