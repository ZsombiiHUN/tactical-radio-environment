#include "..\script_component.hpp"
/*
 * Author: TRE contributors
 * Check a frequency entered in PGM: the channel must work on it (fnc_isInBand). With the band limits setting off that is
 * the radio's whole range, which the default4 preset needs (96.875 to 109.125 MHz).
 *
 * Arguments:
 * 0: Receiver <NUMBER>
 * 1: Frequency in MHz <NUMBER>
 *
 * Return Value:
 * Allowed <BOOL>
 *
 * Example:
 * [0, 60] call tre_sys_prc163_fnc_validFrequency
 *
 * Public: No
 */

params ["_index", "_frequency"];

[_index, _frequency] call FUNC(isInBand)
