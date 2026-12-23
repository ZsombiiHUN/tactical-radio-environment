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
 * [ARGUMENTS] call tre_sys_data_fnc_sendDataEvent
 *
 * Public: No
 */

if (isServer) then {
    _this call FUNC(serverPropDataEvent); // also runs it here
} else {
    ACREs = _this;
    publicVariableServer "ACREs";
};
