#include "script_component.hpp"
/*
 * Author: TRE
 * Splits a frequency into its number and unit for display (30e6 -> ["30", "MHz"], 2.483e9 -> ["2.483", "GHz"]).
 *
 * Arguments:
 * 0: Frequency (Hz) <NUMBER>
 *
 * Return Value:
 * Number and unit <ARRAY>
 *
 * Example:
 * [65.975e6] call tre_arsenal_fnc_formatFrequency
 *
 * Public: No
 */

params [["_hertz", 0, [0]]];

switch (true) do {
    case (_hertz >= 1e9): {[[_hertz / 1e9, 3] call FUNC(formatNumber), "GHz"]};
    case (_hertz >= 1e6): {[[_hertz / 1e6, 3] call FUNC(formatNumber), "MHz"]};
    case (_hertz >= 1e3): {[[_hertz / 1e3, 3] call FUNC(formatNumber), "kHz"]};
    default {[[_hertz, 0] call FUNC(formatNumber), "Hz"]};
};
