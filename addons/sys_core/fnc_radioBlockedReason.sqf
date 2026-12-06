#include "script_component.hpp"
/*
 * Author: TRE
 * Checks whether a unit is physically unable to use a radio: its head is underwater, or it is restrained
 * (ACE handcuffed or surrendering). Each check has its own global CBA setting. Talking directly is not
 * affected by this.
 *
 * Arguments:
 * 0: Unit <OBJECT>
 *
 * Return Value:
 * Reason <STRING> - "" when the unit can use a radio, otherwise "underwater" or "restrained"
 *
 * Example:
 * [acre_player] call tre_sys_core_fnc_radioBlockedReason
 *
 * Public: No
 */

params ["_unit"];

if (isNull _unit) exitWith { "" };

if (GVAR(underwaterRadio) && {[_unit] call FUNC(isHeadUnderwater)}) exitWith { "underwater" };

// ACE captives broadcast both variables to everyone
if (GVAR(restrainedRadio) && {
    _unit getVariable ["ace_captives_isHandcuffed", false] || {_unit getVariable ["ace_captives_isSurrendering", false]}
}) exitWith { "restrained" };

""
