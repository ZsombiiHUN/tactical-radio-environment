#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Update the different rack states.
 *
 * Arguments:
 * 0: Unique Radio ID <STRING>
 * 1: Event <STRING>
 * 2: Event Data <ARRAY>
 * 3: Radio Data <HASH>
 *
 * Return Value:
 * None
 *
 * Example:
 * [ARGUMENTS] call tre_sys_rack_fnc_setState
 *
 * Public: No
 */

params ["_rackId", "", "_eventData", "_radioData"];
_eventData params ["_state", "_value"];

if (_state == "mountedRadio") then {
    [_rackId, _value] call FUNC(indexMountedRadio);
};

HASH_SET(_radioData,_state,_value);
