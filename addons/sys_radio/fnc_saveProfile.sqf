#include "script_component.hpp"
/*
 * Author: TRE
 * Writes the profile to disk soon: several changes in a row (knob turns) become one write.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * None
 *
 * Example:
 * [] call tre_sys_radio_fnc_saveProfile
 *
 * Public: No
 */

if (!isNil QGVAR(profileSavePending)) exitWith {};
GVAR(profileSavePending) = true;
[{saveProfileNamespace; GVAR(profileSavePending) = nil}, [], 2] call CBA_fnc_waitAndExecute;
