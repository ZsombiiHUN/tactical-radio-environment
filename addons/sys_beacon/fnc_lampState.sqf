#include "script_component.hpp"
// Status lamp, as printed on the case: one green blink for 121.5 / 243, then four for 406, green with a position and
// red without a view of the sky. Returns 0 dark, 1 green, 2 red. Time in seconds since the pattern began.
params ["_mode", "_time", "_sky"];
_time = _time mod LAMP_PERIOD;
if (SENDS_HOMING(_mode) && {_time < 0.25}) exitWith { 1 };
if (SENDS_406(_mode) && {_time >= 0.7} && {_time < 2.3} && {((_time - 0.7) mod 0.4) < 0.2}) exitWith { [2, 1] select _sky };
0
