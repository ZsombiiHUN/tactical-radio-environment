#include "..\script_component.hpp"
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
 * [ARGUMENTS] call tre_sys_prc148_fnc_changeState
 *
 * Public: No
 */

params ["_radioId", "_state", ["_menuPage", 0], ["_menuIndex", 0], ["_entryCursor", 0], ["_selectedEntry", -1]];

private _editEntry = false;

if ((count _this) > 4) then {
    _editEntry = true;
};

// Not the radio of the open window: a radio also finishes starting after its window was closed
private _lastState = ["currentState", "menuPage", "menuIndex", "entryCursor", "selectedEntry"] apply {[_radioId, "getState", _x] call EFUNC(sys_data,dataEvent)};
[_radioId, "setState", ["lastState", _lastState]] call EFUNC(sys_data,dataEvent);
[_radioId, "setState", ["editEntry", _editEntry]] call EFUNC(sys_data,dataEvent);
[_radioId, "setState", ["currentState", _state]] call EFUNC(sys_data,dataEvent);
[_radioId, "setState", ["menuPage", _menuPage]] call EFUNC(sys_data,dataEvent);
[_radioId, "setState", ["menuIndex", _menuIndex]] call EFUNC(sys_data,dataEvent);
[_radioId, "setState", ["entryCursor", _entryCursor]] call EFUNC(sys_data,dataEvent);
[_radioId, "setState", ["selectedEntry", _selectedEntry]] call EFUNC(sys_data,dataEvent);


if (_radioId == EGVAR(sys_radio,currentRadioDialog)) then {
    private _display = uiNamespace getVariable QGVAR(currentDisplay);
    [_display] call FUNC(render);
};
