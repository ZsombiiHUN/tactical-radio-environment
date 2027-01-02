#include "script_component.hpp"
/*
 * Author: TRE
 * Setup window: deletes the own template whose name is in the window.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * None
 *
 * Example:
 * [] call tre_sys_radiosetup_fnc_deleteTemplate
 *
 * Public: No
 */

private _name = trim ctrlText (SETUP_DISPLAY displayCtrl IDC_TEMPLATE_NAME);
profileNamespace setVariable [TEMPLATES_KEY, (profileNamespace getVariable [TEMPLATES_KEY, []]) select {(_x select 0) != _name}];
saveProfileNamespace;
[] call FUNC(fillTemplates);
nil
