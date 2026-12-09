#include "script_component.hpp"

ADDON = false;

PREP_RECOMPILE_START;
#include "XEH_PREP.hpp"
PREP_RECOMPILE_END;

// Radio stats by lower-case class name (see fnc_getRadioStats)
GVAR(radioStats) = createHashMap;

// Radios each radio can (or cannot) talk to, by [display name, compatible] (see fnc_getCompatibleRadios)
GVAR(compatibleRadios) = createHashMap;

// Virtual Arsenal tooltips by lower-case class name (see fnc_radioTooltip)
GVAR(radioTooltips) = createHashMap;

// Per-frame handler that puts the radio tooltips into an open Virtual Arsenal (-1: none)
GVAR(vanillaTooltipHandle) = -1;

ADDON = true;
