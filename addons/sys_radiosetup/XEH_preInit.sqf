#include "script_component.hpp"

ADDON = false;

PREP_RECOMPILE_START;
#include "XEH_PREP.hpp"
PREP_RECOMPILE_END;

// Radio setups a Zeus keeps for players who respawn or join later: [scope, rows, mode, talk keys, tell], from the server
if (isNil QGVAR(keptSetups)) then {GVAR(keptSetups) = []};
GVAR(setupCount) = 0;
GVAR(lastSetup) = [];
GVAR(checks) = createHashMap;
GVAR(sidePresets) = createHashMap;

ADDON = true;
