#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Gets the current global output volume for all TRE voices and radios.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * The current TRE global volume (between 0 and 1) <NUMBER>
 *
 * Example:
 * [] call tre_api_fnc_getGlobalVolume;
 *
 * Public: Yes
 */

if (isNil QEGVAR(sys_core,globalVolume)) then {
    nil
};

EGVAR(sys_core,globalVolume)
