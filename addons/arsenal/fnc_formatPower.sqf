#include "script_component.hpp"
/*
 * Author: TRE
 * Splits a transmit power into its number and unit for display (100 -> ["100", "mW"], 2600 -> ["2.6", "W"]).
 *
 * Arguments:
 * 0: Power (mW) <NUMBER>
 *
 * Return Value:
 * Number and unit <ARRAY>
 *
 * Example:
 * [20000] call tre_arsenal_fnc_formatPower
 *
 * Public: No
 */

params [["_milliwatts", 0, [0]]];

if (_milliwatts >= 1000) then {
    [[_milliwatts / 1000, 1] call FUNC(formatNumber), "W"]
} else {
    [[_milliwatts, 0] call FUNC(formatNumber), "mW"]
};
