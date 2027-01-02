#include "script_component.hpp"
/*
 * Author: TRE
 * Setup window: one line that says what Apply will do.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * None
 *
 * Example:
 * [] call tre_sys_radiosetup_fnc_fillSummary
 *
 * Public: No
 */

private _display = SETUP_DISPLAY;
if (isNull _display) exitWith {};

private _names = [];
for "_row" from 0 to MAX_ROWS - 1 do {
    private _radio = _display displayCtrl (IDC_ROW(_row) + ROW_RADIO);
    if (lbCurSel _radio > 0) then {_names pushBack (((_radio lbText lbCurSel _radio) splitString "/") select -1)};
};
private _count = count (_display getVariable [QGVAR(chosen), []]);
private _text = if (_names isEqualTo [] || {_count == 0}) then {LLSTRING(setup_empty)} else {
    format [[LLSTRING(summary), LLSTRING(summary_kept)] select cbChecked (_display displayCtrl IDC_KEEP), _names joinString ", ", _count]
};
private _control = _display displayCtrl IDC_SUMMARY;
_control ctrlSetText _text;
_control ctrlSetTooltip _text;
(_display displayCtrl IDC_APPLY) ctrlEnable (_names isNotEqualTo [] && {_count > 0});
nil
