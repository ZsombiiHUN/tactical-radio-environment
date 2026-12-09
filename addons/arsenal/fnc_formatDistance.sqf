#include "script_component.hpp"
/*
 * Author: TRE
 * Formats a distance for display: metres under 1 km (740 -> "740 m"), else km with one decimal (13100 -> "13.1 km").
 *
 * Arguments:
 * 0: Distance (m) <NUMBER>
 *
 * Return Value:
 * Formatted distance <STRING>
 *
 * Example:
 * [7600] call tre_arsenal_fnc_formatDistance
 *
 * Public: No
 */

params [["_metres", 0, [0]]];

if (_metres < 1000) then {
    format ["%1 m", [_metres, 0] call FUNC(formatNumber)]
} else {
    format ["%1 km", [_metres / 1000, 1] call FUNC(formatNumber)]
};
