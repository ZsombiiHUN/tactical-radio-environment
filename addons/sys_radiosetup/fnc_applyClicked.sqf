#include "script_component.hpp"
/*
 * Author: TRE
 * Setup window: sends the setup to the server and closes the window.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * None
 *
 * Example:
 * [] call tre_sys_radiosetup_fnc_applyClicked
 *
 * Public: No
 */

private _display = SETUP_DISPLAY;
private _setup = [] call FUNC(readSetup);
_setup params ["_rows", "_mode", "_keep", "_keys", "_notify"];
private _chosen = (_display getVariable [QGVAR(chosen), []]) select {!isNull _x};
if (_rows isEqualTo [] || {_chosen isEqualTo []}) exitWith {
    [objNull, LLSTRING(setup_empty)] call BIS_fnc_showCuratorFeedbackMessage;
};
GVAR(lastSetup) = _setup;

// Marked by hand: exactly these players. Otherwise the group or side, so a kept setup fits people who join it later
private _scope = (_display getVariable QGVAR(scopes)) select ((lbCurSel (_display displayCtrl IDC_WHO)) max 0);
private _fitting = ([] call FUNC(players)) select {[_scope, _x] call FUNC(matches)};
if (_fitting isNotEqualTo _chosen && {(_fitting - _chosen) isNotEqualTo [] || {(_chosen - _fitting) isNotEqualTo []}}) then {
    _scope = ["players", _chosen apply {getPlayerUID _x}];
};
["setup", [[_rows, _scope, _chosen] call FUNC(buildAssignments), [_mode, _keep, _keys, _notify]]] call FUNC(sendRequest);
_display closeDisplay 1;
nil
