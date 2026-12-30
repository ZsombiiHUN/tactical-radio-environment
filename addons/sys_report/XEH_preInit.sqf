#include "script_component.hpp"

ADDON = false;

PREP_RECOMPILE_START;
#include "XEH_PREP.hpp"
PREP_RECOMPILE_END;

// Finished transmissions, oldest first, the running ones by talker, and the order in which those are checked
GVAR(entries) = [];
GVAR(active) = createHashMap;
GVAR(queue) = [];
GVAR(lastKey) = 0;
GVAR(handle) = -1; // only runs while someone transmits
GVAR(receivers) = [];
GVAR(receiversTime) = -RECEIVERS_MAX_AGE;

[
    QGVAR(enabled),
    "CHECKBOX",
    [LLSTRING(enabled_displayName), LLSTRING(enabled_description)],
    "TRE",
    true,
    1
] call CBA_fnc_addSetting;

ADDON = true;
