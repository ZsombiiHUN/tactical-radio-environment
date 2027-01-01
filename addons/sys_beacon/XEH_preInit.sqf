#include "script_component.hpp"

ADDON = false;
PREP_RECOMPILE_START;
#include "XEH_PREP.hpp"
PREP_RECOMPILE_END;

// Do not overwrite a snapshot already delivered to a joining client.
// [object, frequencies (MHz), mW, enabled, personal item, unique registration number, position of the mode knob]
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
// Mode knob of the carried RB-2, and the change on its way to the server (fnc_syncMode)
GVAR(mode) = MODE_OFF;
GVAR(sentMode) = MODE_OFF;
GVAR(sendAt) = -1;
GVAR(tries) = 0;
GVAR(holdUntil) = -1;
GVAR(testUntil) = -1;
// Server: registration number -> [side, name, time of the next 406 MHz message]
GVAR(alerts) = createHashMap;
// Registration number -> time of the last 406 MHz message on this map
GVAR(alertTimes) = createHashMap;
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
[
    QGVAR(satellite),
    "CHECKBOX",
    [localize LSTRING(satellite), localize LSTRING(satelliteHint)],
    ["TRE", localize LSTRING(category)],
    true,
    true
] call CBA_fnc_addSetting;
[
    QGVAR(satelliteDelay),
    "SLIDER",
    [localize LSTRING(satelliteDelay), localize LSTRING(satelliteDelayHint)],
    ["TRE", localize LSTRING(category)],
    [0, 900, 60, 0],
    true
] call CBA_fnc_addSetting;
ADDON = true;
