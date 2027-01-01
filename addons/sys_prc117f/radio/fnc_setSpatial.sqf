#include "..\script_component.hpp"
/*
 * Author: ACRE2Team
 * SHORT DESCRIPTION
 *
 * Arguments:
 * 0: ARGUMENT ONE <TYPE>
 * 1: ARGUMENT TWO <TYPE>
 *
 * Return Value:
 * RETURN VALUE <TYPE>
 *
 * Example:
 * [ARGUMENTS] call tre_sys_prc117f_fnc_setSpatial
 *
 * Public: No
 */

params ["", "", "_eventData", "_radioData"];

private _spatial = _eventData;

// Runs on every machine. Written directly: a setState event would be sent to everybody again by each of them.
HASH_SET(_radioData,"ACRE_INTERNAL_RADIOSPATIALIZATION",_spatial);
