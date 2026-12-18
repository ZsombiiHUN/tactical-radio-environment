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
 * [ARGUMENTS] call tre_sys_prc117f_fnc_render
 *
 * Public: No
 */

private ["_display"];
if (_this isNotEqualTo []) then {
    _display = _this select 0;
    uiNamespace setVariable [QGVAR(currentDisplay), _display];
} else {
    _display = uiNamespace getVariable [QGVAR(currentDisplay), displayNull];
};

private _knobPosition = GET_STATE_DEF("knobPosition",1);
private _knobImageStr = format ["\z\tre\addons\sys_prc117f\Data\panel\mode%1.paa", _knobPosition];
(_display displayCtrl ICON_KNOB) ctrlSetText _knobImageStr;
(_display displayCtrl ICON_KNOB) ctrlCommit 0;

true
