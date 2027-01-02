#include "script_component.hpp"
/*
 * Author: TRE
 * Setup window: shows a setup from a template, a player or the last time. Radios of mods that are not loaded are left
 * out.
 *
 * Arguments:
 * 0: Setup as fnc_readSetup gives it <ARRAY>
 *
 * Return Value:
 * None
 *
 * Example:
 * [[[["ACRE_PRC152", 3, 0, -2, "HIGHER", false]], 0, false, true, true]] call tre_sys_radiosetup_fnc_writeSetup
 *
 * Public: No
 */

params ["_setup"];
_setup params [["_rows", [], [[]]], ["_mode", MODE_GIVE, [0]], ["_keep", false, [false]], ["_keys", true, [true]], ["_notify", true, [true]]];

private _display = SETUP_DISPLAY;
_rows = _rows select {(_x select 0) call EFUNC(sys_radio,isBaseClassRadio)};
for "_row" from 0 to MAX_ROWS - 1 do {
    private _fnc_control = {_display displayCtrl (IDC_ROW(_row) + _this)};
    (_rows param [_row, []]) params [["_class", ""], ["_channel", 1], ["_who", WHO_ALL], ["_ear", EAR_KEEP], ["_name", ""], ["_perGroup", false]];
    private _radio = ROW_RADIO call _fnc_control;
    private _index = 0;
    for "_i" from 1 to (lbSize _radio) - 1 do {
        if ((_radio lbData _i) == _class) then {_index = _i};
    };
    _radio lbSetCurSel _index;
    [_row, _channel, _ear] call FUNC(fillRow);
    (ROW_WHO call _fnc_control) lbSetCurSel _who; // the list has the order of WHO_*
    (ROW_NAME call _fnc_control) ctrlSetText _name;
    (ROW_GROUP call _fnc_control) cbSetChecked _perGroup;
};
(_display displayCtrl IDC_MODE) lbSetCurSel _mode; // in the order of MODE_*
(_display displayCtrl IDC_KEEP) cbSetChecked _keep;
(_display displayCtrl IDC_KEYS) cbSetChecked _keys;
(_display displayCtrl IDC_NOTIFY) cbSetChecked _notify;
[] call FUNC(fillSummary);
nil
