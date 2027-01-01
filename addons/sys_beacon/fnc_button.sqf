#include "script_component.hpp"
/*
 * Author: TRE
 * Keys: TEST of the rescue beacon, and those of the homing receiver.
 *
 * Arguments:
 * 0: Key: "test", "power", "volume", "lamp", "peak", "attenuate" or "mhz" <STRING>
 *
 * Return Value:
 * None
 *
 * Example:
 * ["test"] call tre_sys_beacon_fnc_button
 *
 * Public: No
 */

params ["_key"];
if (_key == "test") exitWith {
    // Lamp only, nothing is sent
    if (GVAR(mode) == MODE_OFF) then { GVAR(testUntil) = diag_tickTime + LAMP_PERIOD };
    ["Acre_GenericClick", [0, 0, 0], [0, 0, 0], 0.6, false] call EFUNC(sys_sounds,playSound);
};
if (_key == "power") exitWith {[GVAR(frequency)] call FUNC(toggleReceiver)};
if (!GVAR(receiverActive)) exitWith {};
switch (_key) do {
    case "volume": { GVAR(volume) = (GVAR(volume) + 1) mod 3 };
    case "lamp": { GVAR(lamp) = !GVAR(lamp) };
    case "peak": { GVAR(peakHold) = !GVAR(peakHold); GVAR(peak) = 0 };
    case "attenuate": {
        GVAR(attenuation) = (GVAR(attenuation) + 20) mod 60;
        GVAR(peak) = 0;
    };
    case "mhz": {
        GVAR(frequency) = [GUARD_MHZ, 121.5] select (GVAR(frequency) == GUARD_MHZ);
        GVAR(links) = [];
        GVAR(peak) = 0;
    };
};
