#include "..\script_component.hpp"
/*
 * Author: TRE contributors
 * Check a frequency entered in PGM: it must be in one of the radio's bands (tre_receiverBands of every channel, so the
 * gaps between them are refused even when the band limits setting is off) and allowed for this channel (fnc_isInBand).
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

private _bands = [];
{_bands append _x} forEach GVAR(receiverBands);
(_bands findIf {_frequency >= (_x select 0) && {_frequency <= (_x select 1)}}) != -1
    && {[_index, _frequency] call FUNC(isInBand)}
