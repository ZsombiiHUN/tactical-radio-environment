#include "..\script_component.hpp"
/*
 * Author: TRE contributors
 * Build the text of every page except HOME: FREQ, GPS/TIME, and the current prompt, list or field.
 *
 * Arguments:
 * 0: Radio ID <STRING>
 * 1: Receiver in focus <NUMBER>
 * 2: Receivers <ARRAY>
 * 3: Channel data of each receiver <ARRAY>
 *
 * Return Value:
 * Page <ARRAY>
 * 0: Title <STRING>
 * 1: Text at the right of the title <STRING>
 * 2: Up to five rows <ARRAY>
 * 3: Values at the right of the rows <ARRAY>
 * 4: Highlighted row, -1 for none <NUMBER>
 * 5: First row shown and number of rows, empty when all rows fit <ARRAY>
 * 6: Large text in the middle <STRING>
 *
 * Example:
 * ["ACRE_PRC163_ID_1", 0, [[0,1,0,0,0], [1,1,0,0,0]], [_data, _data]] call tre_sys_prc163_fnc_menuRows
 *
 * Public: No
 */

params ["_radioId", "_focus", "_receivers", "_channels"];

private _menu = GVAR(menu);
private _switch = [localize LSTRING(off), localize LSTRING(on)];
private _names = [localize LSTRING(m1), localize LSTRING(m2)];
// "30-88 118-174 225-512"
private _bandText = {
    params ["_index"];
    (GVAR(receiverBands) param [_index, []]) apply {format ["%1-%2", _x select 0, _x select 1]} joinString " "
};

if (_menu == "" && {GVAR(page) == 1}) exitWith {
    private _rows = [];
    {
        private _preset = (_receivers select _forEachIndex) select RX_CHANNEL;
        _rows pushBack format [localize LSTRING(freqLine), _names select _forEachIndex, [_preset + 1, 2] call CBA_fnc_formatNumber,
            HASH_GET(_x,"power"), _switch select (HASH_GET(_x,"squelch") > 0)];
        _rows pushBack format [localize LSTRING(freqPair), HASH_GET(_x,"frequencyRX") toFixed 5, HASH_GET(_x,"frequencyTX") toFixed 5];
    } forEach _channels;
    [localize LSTRING(freq), "", [_rows select 0, _rows select 1, "", _rows select 2, _rows select 3], []]
};
if (_menu == "") exitWith {
    private _zulu = PANEL_STATE(_radioId,"panelZulu",false);
    [localize LSTRING(gps), "", [
        "", format [localize LSTRING(grid), mapGridPosition acre_player], "",
        ([_zulu] call FUNC(clock)) + " " + ([localize LSTRING(local), localize LSTRING(utc)] select _zulu)
    ], []]
};

private _title = switch (_menu) do {
    case "audio": {localize LSTRING(audio)};
    case "display": {localize LSTRING(display)};
    case "pgm": {format [localize LSTRING(pgm), GVAR(preset) + 1]};
    case "zero": {localize LSTRING(zeroTitle)};
    case "goto": {localize LSTRING(go)};
    case "pick": {localize LSTRING(pick)};
    case "bands": {localize LSTRING(bands)};
    case "info": {localize LSTRING(info)};
    default {localize LSTRING(opt)};
};
private _items = [_menu] call FUNC(menuItems);
if (GVAR(field) != "") then {_title = format ["%1  %2", _title, (_items select GVAR(cursor)) select 1]};
if (GVAR(error) != "") exitWith {[_title, "", ["", GVAR(error), "", localize LSTRING(cont)], []]};

// A list of texts with the chosen one highlighted
private _list = {
    params ["_labels", "_values", "_cursor", "_corner"];
    private _total = count _labels;
    private _first = 0 max ((_cursor - 2) min (_total - LCD_ROWS));
    [_title, _corner, _labels select [_first, LCD_ROWS], _values select [_first, LCD_ROWS], _cursor - _first, [[], [_first, _total]] select (_total > LCD_ROWS)]
};
if (GVAR(field) != "") exitWith {
    (_items select GVAR(cursor)) params ["_field", "", "", ["_labels", []]];
    if (_labels isNotEqualTo []) exitWith {[_labels, [], GVAR(choice), localize LSTRING(editHint)] call _list};
    private _hints = switch (_field) do {
        case "frequencyTX": {[localize LSTRING(txHint), [[0, _focus] select GVAR(bandLimits)] call _bandText]};
        case "frequencyRX": {[localize LSTRING(decimal), [[0, _focus] select GVAR(bandLimits)] call _bandText]};
        case "CTCSSTx";
        case "CTCSSRx": {[localize LSTRING(decimal), "67-254.1"]};
        default {["", ""]};
    };
    private _entry = if (GVAR(entry) == "=") then {localize LSTRING(useRX)} else {GVAR(entry) + "_"};
    // The old value starts in the same column as the entry below it
    private _now = localize LSTRING(now);
    while {count _now < 7} do {_now = _now + " "};
    [_title, "", [_now + GVAR(original), "", localize LSTRING(new)] + _hints, [], -1, [], _entry]
};
switch (_menu) do {
    case "zero": {[_title, "", ["", "", localize LSTRING(prompt)], []]};
    case "goto";
    case "pick": {[_title, "", ["", "", "", "", format [localize LSTRING(presetRange), PRESET_COUNT]], [], -1, [], GVAR(entry) + "_"]};
    case "bands": {
        [_title, _switch select GVAR(bandLimits), [_names select 0, "", _names select 1], [[0] call _bandText, "", [1] call _bandText]]
    };
    case "info": {[_title, "", ["", format [localize LSTRING(system), QUOTE(VERSION_STR)], "", _radioId], []]};
    default {
        private _receiver = _receivers select _focus;
        private _preset = [_receiver select RX_CHANNEL, GVAR(preset)] select (_menu == "pgm");
        private _values = _items apply {
            _x params ["_field", "", ["_choices", []], ["_labels", []]];
            // The OPT rows that open a menu show its first setting
            private _shown = switch (_field) do {
                case "audio": {"ear"};
                case "display": {"light"};
                default {_field};
            };
            if (_shown != _field) then {
                ((([_field] call FUNC(menuItems)) select 0)) params ["", "", "_subChoices", "_subLabels"];
                _choices = _subChoices;
                _labels = _subLabels;
            };
            switch (true) do {
                case (_field in ["lock", "info"]): {""};
                case (_field == "bands"): {_switch select GVAR(bandLimits)};
                default {
                    private _value = [_radioId, _shown, _receiver, _preset] call FUNC(menuValue);
                    switch (true) do {
                        case (_choices isNotEqualTo []): {_labels param [_choices find _value, ""]};
                        case (_field == "description"): {_value};
                        case (_field in ["frequencyRX", "frequencyTX"]): {_value toFixed 5};
                        case (_field == "TEK" && {PANEL_STATE(_radioId,"zeroized",false)}): {"--"};
                        case (_field in ["CTCSSTx", "CTCSSRx"] && {_value == 0}): {localize LSTRING(off)};
                        default {str _value};
                    }
                };
            }
        };
        [_items apply {_x select 1}, _values, GVAR(cursor), format ["%1/%2", GVAR(cursor) + 1, count _items]] call _list
    };
}
