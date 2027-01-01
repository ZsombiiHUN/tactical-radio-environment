#include "script_component.hpp"
/*
 * Author: TRE
 * Tunes the DF-2 of this player to a frequency and switches it on. Its MHZ key goes back to 121.5 and 243 MHz.
 *
 * Arguments:
 * 0: Frequency, 30 to 512 MHz <NUMBER>
 *
 * Return Value:
 * Done <BOOL>
 *
 * Example:
 * [150] call tre_sys_beacon_fnc_tuneReceiver
 *
 * Public: No
 */

params [["_frequency", 0, [0]]];
if (!hasInterface || {!finite _frequency} || {_frequency < 30} || {_frequency > 512}) exitWith {false};
GVAR(frequency) = _frequency;
GVAR(volume) = GVAR(volume) max 1;
GVAR(finderLinks) = [];
[] call FUNC(resetMarks);
true
