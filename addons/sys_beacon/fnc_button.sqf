#include "script_component.hpp"
/*
 * Author: TRE
 * Keys and knobs: TEST of the rescue beacon, and those of the DF-2.
 *
 * Arguments:
 * 0: "test", "mode", "mhz", "lamp", "volume" or "att" <STRING>
 * 1: Knobs: steps to turn, -1 for one back <NUMBER> (default: 1)
 *
 * Return Value:
 * None
 *
 * Example:
 * ["att", 1] call tre_sys_beacon_fnc_button
 *
 * Public: No
 */

params ["_key", ["_step", 1]];
private _click = { ["Acre_GenericClick", [0, 0, 0], [0, 0, 0], 0.6, false] call EFUNC(sys_sounds,playSound) };
if (_key == "test") exitWith {
    // Lamp only, nothing is sent
    if (GVAR(mode) == MODE_OFF) then { GVAR(testUntil) = diag_tickTime + LAMP_PERIOD };
    call _click;
};
if !([] call FUNC(finderHeld)) exitWith {};
switch (_key) do {
    case "volume": {
        private _volume = ((GVAR(volume) + _step) max 0) min 3;
        if (_volume != GVAR(volume)) then { GVAR(volume) = _volume; call _click };
    };
    case "att": {
        private _attenuation = ((GVAR(attenuation) + 20 * _step) max 0) min 60;
        if (_attenuation != GVAR(attenuation)) then {
            GVAR(attenuation) = _attenuation;
            [] call FUNC(resetMarks);
            call _click;
        };
    };
    // Keys do nothing while the receiver is off
    case "mode": {
        if (GVAR(volume) > 0) then { GVAR(nullMode) = !GVAR(nullMode); call _click };
    };
    case "mhz": {
        if (GVAR(volume) > 0) then {
            GVAR(frequency) = [GUARD_MHZ, 121.5] select (GVAR(frequency) == GUARD_MHZ);
            GVAR(finderLinks) = [];
            [] call FUNC(resetMarks);
            call _click;
        };
    };
    case "lamp": {
        if (GVAR(volume) > 0) then { GVAR(lamp) = !GVAR(lamp); call _click };
    };
};
