#include "script_component.hpp"
/*
 * Author: TRE
 * Checks whether a unit can start or continue a radio transmission.
 *
 * Arguments:
 * 0: Unit <OBJECT>
 * 1: Starting a new transmission (default false) <BOOL>
 *
 * Return Value:
 * Reason <STRING> - "", "underwater", "restrained" or "disabled"
 *
 * Example:
 * [acre_player] call tre_sys_core_fnc_radioBlockedReason
 *
 * Public: No
 */

params ["_unit", ["_starting", false]];

if (isNull _unit) exitWith { "" };

if (GVAR(underwaterRadio) && {[_unit] call FUNC(isHeadUnderwater)}) exitWith { "underwater" };

// ACE captives broadcast both variables to everyone
if (GVAR(restrainedRadio) && {
    _unit getVariable ["ace_captives_isHandcuffed", false] || {_unit getVariable ["ace_captives_isSurrendering", false]}
}) exitWith { "restrained" };

// Always enforce TRE and ACE flags at key-down. UM can also change the ACE flags mid-PTT.
if (_starting && {_unit getVariable [QGVAR(isDisabled), false] || {_unit getVariable [QGVAR(isDisabledRadio), false]}}) exitWith { "disabled" };
if ((_unit getVariable ["acre_sys_core_isDisabledRadio", false] || {_unit getVariable ["acre_sys_core_isDisabled", false]}) && {
    _starting || {[] call FUNC(isUnconsciousVoiceManaged)}
}) exitWith { "disabled" };

""
