#include "script_component.hpp"
/*
 * Author: TRE
 * Setup window: lists the templates.
 *
 * Arguments:
 * 0: Template to choose, without loading it <STRING> (default: "")
 *
 * Return Value:
 * None
 *
 * Example:
 * [] call tre_sys_radiosetup_fnc_fillTemplates
 *
 * Public: No
 */

params [["_name", ""]];

private _control = SETUP_DISPLAY displayCtrl IDC_TEMPLATE;
lbClear _control;
_control lbAdd LLSTRING(setup_noTemplate);
private _select = 0;
{
    _x params ["_template", "", "_own"];
    private _index = _control lbAdd _template;
    _control lbSetData [_index, ["", _template] select _own];
    _control lbSetValue [_index, _forEachIndex];
    if (_own && {_template == _name}) then {_select = _index};
} forEach ([] call FUNC(templates));
_control lbSetCurSel _select;
nil
