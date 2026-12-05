#include "script_component.hpp"

ADDON = false;

PREP_RECOMPILE_START;
#include "XEH_PREP.hpp"
PREP_RECOMPILE_END;

// Transmitter ID -> receiver ID -> entry, see fnc_getSignalCacheEntry
GVAR(signalCache) = createHashMap;

if (hasInterface) then {
    DGVAR(showSignalHint) = false;
    DGVAR(terrainScaling) = 1;
    DGVAR(omnidirectionalRadios) = 0;
};

// CBA Settings
#include "initSettings.inc.sqf"

ADDON = true;
