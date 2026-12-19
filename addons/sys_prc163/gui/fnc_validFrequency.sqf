#include "..\script_component.hpp"
/*
 * Author: TRE contributors
 * Check the programming bands even when receiver limits are disabled.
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

(_frequency >= 30 && {_frequency <= 88} || {_frequency >= 118 && {_frequency <= 174}} || {_frequency >= 225 && {_frequency <= 512}})
    && {[_index, _frequency] call FUNC(isInBand)}
