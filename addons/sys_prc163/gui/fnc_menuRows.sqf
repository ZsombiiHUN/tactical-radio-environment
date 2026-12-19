#include "..\script_component.hpp"
/*
 * Author: TRE contributors
 * Build five rows for the current prompt, list or field.
 *
 * Arguments:
 * 0: Radio ID <STRING>
 *
 * Return Value:
 * LCD text <ARRAY>
 *
 * Example:
 * ["ACRE_PRC163_ID_1"] call tre_sys_prc163_fnc_menuRows
 *
 * Public: No
 */

params ["_radioId"];

if (GVAR(error) != "") exitWith {["", GVAR(error), "", localize LSTRING(cont), ""]};
private _menu = GVAR(menu);
private _items = [_menu] call FUNC(menuItems);
if (GVAR(field) != "") exitWith {
    (_items select GVAR(cursor)) params ["_field", "_label", "", ["_labels", []]];
    private _hint = switch (_field) do {
        case "frequencyTX": {localize LSTRING(txHint)};
        case "frequencyRX";
        case "CTCSSTx";
        case "CTCSSRx": {localize LSTRING(decimal)};
        default {""};
    };
    if (_labels isNotEqualTo []) exitWith {
        [_label, "", _labels select GVAR(choice), "", localize LSTRING(editHint)]
    };
    private _entry = if (GVAR(entry) == "=") then {localize LSTRING(useRX)} else {GVAR(entry) + "_"};
    [_label, GVAR(original), "", _entry, _hint]
};
switch (_menu) do {
    case "zero": {["", "", localize LSTRING(prompt), "", ""]};
    case "goto";
    case "pick": {
        [[localize LSTRING(go), localize LSTRING(pick)] select (_menu == "pick"), "", GVAR(entry) + "_", "", ""]
    };
    case "bands": {["", localize LSTRING(bands), "", [localize LSTRING(off), localize LSTRING(on)] select GVAR(bandLimits), ""]};
    case "info": {[localize LSTRING(info), "", format [localize LSTRING(system), QUOTE(VERSION_STR)], _radioId, ""]};
    default {
        private _title = switch (_menu) do {
            case "audio": {localize LSTRING(audio)};
            case "display": {localize LSTRING(display)};
            case "pgm": {format [localize LSTRING(pgm), GVAR(preset) + 1]};
            default {localize LSTRING(opt)};
        };
        private _rows = [_title];
        private _first = 4 * floor (GVAR(cursor) / 4);
        for "_i" from _first to _first + 3 do {
            private _label = if (_i < count _items) then {(_items select _i) select 1} else {""};
            _rows pushBack (([" ", ">"] select (_i == GVAR(cursor))) + " " + _label);
        };
        _rows
    };
}
