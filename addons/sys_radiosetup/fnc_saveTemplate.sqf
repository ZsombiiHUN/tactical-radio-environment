#include "script_component.hpp"
/*
 * Author: TRE
 * Setup window: saves the setup under the name in the window, in the Arma profile. The same name replaces the old one.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * None
 *
 * Example:
 * [] call tre_sys_radiosetup_fnc_saveTemplate
 *
 * Public: No
 */

private _name = trim ctrlText (SETUP_DISPLAY displayCtrl IDC_TEMPLATE_NAME);
if (_name == "") exitWith {
    [objNull, LLSTRING(template_noName)] call BIS_fnc_showCuratorFeedbackMessage;
};

private _own = (profileNamespace getVariable [TEMPLATES_KEY, []]) select {(_x select 0) != _name};
_own pushBack [_name, [] call FUNC(readSetup)];
profileNamespace setVariable [TEMPLATES_KEY, _own];
saveProfileNamespace;
[_name] call FUNC(fillTemplates);
nil
