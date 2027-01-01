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

// Radio ID (plus frequency for multi-channel radios) -> [frequency, level (dBm), time, position, version, running, sum (mW), round, antenna object,
// its position]
GVAR(jamCache) = createHashMap;
GVAR(jamRound) = 0;
// Receivers playing noise -> true
GVAR(noisyRadios) = createHashMap;

// Jammer ID -> sides last seen with a jammer that follows its owner (fnc_getActiveJammers)
GVAR(lastOwnerSides) = createHashMap;

// RJ-1 of this player: switch, preset (1 to 5), change on its way to the server (fnc_soldierPFH), lamps lit until
GVAR(soldierSwitch) = SWITCH_OFF;
GVAR(soldierPreset) = 1;
GVAR(soldierShown) = 0;
GVAR(soldierSendAt) = -1;
GVAR(soldierTries) = 0;
GVAR(soldierLampTest) = -1;

if (isServer) then {
    // ID of an RJ-1's jammer -> who carries it (fnc_soldierRequest)
    GVAR(soldierJammers) = createHashMap;
    // Global jammer ID -> owner ID of the machine that added it; -> Eden module that added it; client owner ID ->
    // [window start, requests] (fnc_serverRequest)
    GVAR(owners) = createHashMap;
    GVAR(modules) = createHashMap;
    GVAR(requests) = createHashMap;
};

ADDON = true;
