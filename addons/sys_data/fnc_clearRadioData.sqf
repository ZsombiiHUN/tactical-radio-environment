#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Removes everything this machine knows about a radio or rack.
 *
 * Arguments:
 * 0: Unique radio ID <STRING>
 *
 * Return Value:
 * None
 *
 * Example:
 * ["acre_prc152_id_1"] call tre_sys_data_fnc_clearRadioData
 *
 * Public: No
 */

params ["_radioId"];

HASH_SET(GVAR(radioData),_radioId,nil);
if (HASH_HASKEY(GVAR(radioScratchData),_radioId)) then {
    HASH_REM(GVAR(radioScratchData),_radioId);
};
