#include "script_component.hpp"

ADDON = false;

PREP_RECOMPILE_START;
#include "XEH_PREP.hpp"
PREP_RECOMPILE_END;

#include "initSettings.inc.sqf"

// Bands (MHz) of the radio and of each channel (R/T), see fnc_isInBand
private _config = configFile >> "CfgAcreComponents" >> "ACRE_PRC163";
GVAR(radioBand) = getArray (_config >> "tre_band");
GVAR(receiverBands) = getArray (_config >> "tre_receiverBands");

[] call FUNC(presetInformation);

GVAR(currentRadioId) = "";
GVAR(zeroized) = createHashMap;
GVAR(locked) = createHashMap;
GVAR(lights) = createHashMap;
GVAR(zulu) = createHashMap;
GVAR(lastSQL) = createHashMap;
[] call FUNC(resetPanel);
GVAR(renderPFH) = -1;

ADDON = true;
