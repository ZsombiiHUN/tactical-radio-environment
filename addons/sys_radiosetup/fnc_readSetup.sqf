#include "script_component.hpp"
/*
 * Author: TRE
 * Setup window: reads what is set. Rows end with "every group its own channel".
 *
 * Arguments:
 * None
 *
 * Return Value:
 * [rows, mode, keep, talk keys in order, tell the players] <ARRAY>
 *
 * Example:
 * [] call tre_sys_radiosetup_fnc_readSetup
 *
 * Public: No
 */

private _display = SETUP_DISPLAY;
private _rows = [];
for "_row" from 0 to MAX_ROWS - 1 do {
    private _fnc_control = {_display displayCtrl (IDC_ROW(_row) + _this)};
    private _fnc_value = {
        private _control = _this call _fnc_control;
        _control lbValue lbCurSel _control
    };
    private _radio = ROW_RADIO call _fnc_control;
    private _class = _radio lbData lbCurSel _radio;
    if (_class == "") then {continue};

    private _channel = ROW_CHANNEL call _fnc_value;
    if (_class == "ACRE_PRC163" || {_channel != NO_CHANGE && {ctrlShown (ROW_SECOND call _fnc_control)}}) then {
        _channel = [_channel, ROW_SECOND call _fnc_value];
    };
    private _name = if (ctrlEnabled (ROW_NAME call _fnc_control)) then {(trim ctrlText (ROW_NAME call _fnc_control)) select [0, NAME_LENGTH]} else {""};
    private _perGroup = ctrlEnabled (ROW_GROUP call _fnc_control) && {cbChecked (ROW_GROUP call _fnc_control)};
    _rows pushBack [_class, _channel, ROW_WHO call _fnc_value, ROW_EAR call _fnc_value, _name, _perGroup];
};
private _mode = _display displayCtrl IDC_MODE;
[
    _rows,
    _mode lbValue lbCurSel _mode,
    cbChecked (_display displayCtrl IDC_KEEP),
    cbChecked (_display displayCtrl IDC_KEYS),
    cbChecked (_display displayCtrl IDC_NOTIFY)
]
