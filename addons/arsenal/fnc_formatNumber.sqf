#include "script_component.hpp"
/*
 * Author: TRE
 * Formats a number with at most the given decimals and no trailing zeros (2.50 -> "2.5", 20.0 -> "20").
 *
 * Arguments:
 * 0: Number <NUMBER>
 * 1: Most decimals <NUMBER>
 *
 * Return Value:
 * Formatted number <STRING>
 *
 * Example:
 * [65.975, 3] call tre_arsenal_fnc_formatNumber
 *
 * Public: No
 */

params [["_value", 0, [0]], ["_decimals", 0, [0]]];

private _text = _value toFixed _decimals;
if (_text find "." >= 0) then {
    while {_text select [count _text - 1] == "0"} do {
        _text = _text select [0, count _text - 1];
    };
    if (_text select [count _text - 1] == ".") then {
        _text = _text select [0, count _text - 1];
    };
};

_text
