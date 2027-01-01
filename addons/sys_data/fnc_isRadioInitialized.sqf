#include "script_component.hpp"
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
 * [ARGUMENTS] call tre_sys_data_fnc_isRadioInitialized
 *
 * Public: No
 */

params ["_radioId"];

private _radioData = HASH_GET(GVAR(radioData),_radioId);
if (isNil "_radioData") exitWith { false };

// An ID that was handed out has an empty hash until initializeComponent has run. It stays empty if a gear script
// changed the inventory in the meantime, and the same ID can be in a saved loadout.
HASH_HASKEY(_radioData,"acre_radioConnectionData")
