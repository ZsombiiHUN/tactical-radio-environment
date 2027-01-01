#include "script_component.hpp"

ADDON = false;
PREP_RECOMPILE_START;
#include "XEH_PREP.hpp"
PREP_RECOMPILE_END;

// Do not overwrite a snapshot already delivered to a joining client.
// [object, MHz, mW, enabled, personal item, unique registration number]
if (isNil QGVAR(sources)) then {
    GVAR(sources) = [];
};
GVAR(serial) = 0;
GVAR(receiverActive) = false;
GVAR(receiver) = objNull;
GVAR(frequency) = GUARD_MHZ;
GVAR(samples) = createHashMap;
GVAR(cursor) = 0;
GVAR(links) = [];
GVAR(nextPulse) = 0;
GVAR(nextRadioPulse) = 0;
GVAR(volume) = 0;
GVAR(attenuation) = 0;
GVAR(lamp) = false;
GVAR(peakHold) = true;
GVAR(peak) = 0;
GVAR(peakUntil) = 0;
GVAR(txFrequency) = GUARD_MHZ;
GVAR(armedUntil) = -1;
GVAR(testUntil) = -1;
GVAR(lights) = [];
GVAR(transmitting) = false;
GVAR(personalSerial) = -1;
[
    QGVAR(radioVolume),
    "SLIDER",
    [localize LSTRING(radioVolume), localize LSTRING(radioVolumeHint)],
    ["TRE", localize LSTRING(category)],
    [0, 1, 0.5, 2, true],
    false
] call CBA_fnc_addSetting;
ADDON = true;
