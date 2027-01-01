#include "script_component.hpp"
/*
 * Author: TRE
 * Status lamp, as printed on the case: one green blink for 121.5 / 243, then four for 406, green with a position and
 * red without a view of the sky.
 *
 * Arguments:
 * 0: Position of the mode knob, 0 to 3 <NUMBER>
 * 1: Time since the pattern began (s) <NUMBER>
 * 2: View of the sky <BOOL>
 *
 * Return Value:
 * 0 dark, 1 green, 2 red <NUMBER>
 *
 * Example:
 * [3, diag_tickTime, true] call tre_sys_beacon_fnc_lampState
 *
 * Public: No
 */

params ["_mode", "_time", "_sky"];
_time = _time mod LAMP_PERIOD;
if (SENDS_HOMING(_mode) && {_time < 0.25}) exitWith { 1 };
if (SENDS_406(_mode) && {_time >= 0.7} && {_time < 2.3} && {((_time - 0.7) mod 0.4) < 0.2}) exitWith { [2, 1] select _sky };
0
