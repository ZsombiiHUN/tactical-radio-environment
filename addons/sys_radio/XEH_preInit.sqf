#include "script_component.hpp"

ADDON = false;

PREP_RECOMPILE_START;
#include "XEH_PREP.hpp"
PREP_RECOMPILE_END;

// Define caches to save repetitive config lookups.
GVAR(radioUniqueCache) = HASH_CREATE;
GVAR(radioBaseClassCache) = HASH_CREATE;
GVAR(radioIsBaseClassCache) = HASH_CREATE;
GVAR(receiverCounts) = createHashMap;

GVAR(defaultRadios) = [] call EFUNC(sys_core,getAllRadios);

if (hasInterface) then {
    //DGVAR(workingRadioList) = [];

    // Addition for compat: Compat features / remote features can add a radio here.
    // TODO: not managed by monitorRadios yet
    DGVAR(auxRadioList) = [];
    DGVAR(pendingClaim) = 0;
    DGVAR(replacementRadioIdList) = [];

    // handler callbacks
    //DGVAR(radioListHandlers) = [];
    //DGVAR(lostRadioHandlers) = [];
    //DGVAR(gotRadioHandlers) = [];

    DGVAR(currentRadioDialog) = "";

    // Remember radio channels and push-to-talk order
    GVAR(radioSlots) = createHashMap; // place of each carried radio among those of its model
    GVAR(missionChannels) = createHashMap; // channels set by the mission, until it ends
    GVAR(restoredPTT) = []; // the last order that was restored or chosen by the player

    DVAR(ACRE_ACTIVE_RADIO) = "";
    DVAR(ACRE_SPECTATOR_RADIOS) = [];
};

#include "initSettings.inc.sqf"

ADDON = true;
