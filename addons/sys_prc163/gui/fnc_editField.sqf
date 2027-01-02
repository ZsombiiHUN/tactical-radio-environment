#include "..\script_component.hpp"
/*
 * Author: TRE contributors
 * Edit a single field and merge it into the latest preset on confirmation.
 *
 * Arguments:
 * 0: Radio ID <STRING>
 * 1: Key <STRING>
 * 2: Focus <NUMBER>
 * 3: Menu row <ARRAY>
 *
 * Return Value:
 * None
 *
 * Example:
 * ["ACRE_PRC163_ID_1", "1", 0, ["TEK", "KEY"]] call tre_sys_prc163_fnc_editField
 *
 * Public: No
 */

params ["_radioId", "_key", "_focus", "_item"];
_item params ["_field", "", ["_values", []]];
private _entry = GVAR(entry);
private _decimal = _field in ["frequencyRX", "frequencyTX", "CTCSSTx", "CTCSSRx"];
if (_key == "LEFT" || {_key == "CLR" && {_entry == ""}}) exitWith {
    GVAR(field) = "";
    GVAR(entry) = "";
};
if (_key == "CLR") exitWith {
    GVAR(lastTap) = -1;
    GVAR(entry) = if (_entry == "=") then {""} else {_entry select [0, count _entry - 1]};
};
if (_key != "ENT") exitWith {
    if (_values isNotEqualTo []) exitWith {
        // The choices are a list, so 6 and 9 move through it like in the menus
        if (_key in ["+", "-", "6", "9"]) then {
            GVAR(choice) = (GVAR(choice) + count _values + ([-1, 1] select (_key in ["+", "9"]))) mod count _values;
        };
    };
    if (_key == "-" && {_field == "frequencyTX"}) exitWith {GVAR(entry) = "="};
    if (_entry == "=") then {_entry = ""};
    if (_key == "+" && {_decimal && {_entry != "" && {!("." in _entry)}}}) exitWith {
        GVAR(entry) = _entry + ".";
    };
    if !(_key in "0123456789") exitWith {};
    if (_field == "description") exitWith {
        private _letters = ["0 ", "ABC1", "DEF2", "GHI3", "JKL4", "MNO5", "PQR6", "STU7", "VWX8", "YZ?9"] select parseNumber _key;
        private _tap = 0;
        if (diag_tickTime - GVAR(lastTap) < 0.8 && {_key == GVAR(lastKey)}) then {
            _entry = _entry select [0, count _entry - 1];
            _tap = (GVAR(tap) + 1) mod count _letters;
        };
        if (count _entry < 10) then {
            GVAR(entry) = _entry + (_letters select [_tap, 1]);
            GVAR(lastTap) = diag_tickTime;
            GVAR(lastKey) = _key;
            GVAR(tap) = _tap;
        };
    };
    if (count _entry < 9) then {GVAR(entry) = _entry + _key};
};

private _data = [_radioId, "getChannelData", GVAR(preset)] call EFUNC(sys_data,dataEvent);
private _value = switch (true) do {
    case (_values isNotEqualTo []): {_values select GVAR(choice)};
    case (_entry == "="): {HASH_GET(_data,"frequencyRX")};
    case (_field == "description"): {trim _entry};
    default {parseNumber _entry};
};
private _valid = switch (_field) do {
    case "description": {_value != ""};
    case "frequencyRX";
    case "frequencyTX": {[_focus, _value] call FUNC(validFrequency)};
    case "TEK": {_value >= 1 && {_value <= 99}};
    case "CTCSSTx";
    case "CTCSSRx": {_value == 0 || {_value >= 67 && {_value <= 254.1}}};
    case "squelch": {_value >= 0 && {_value <= 116}};
    default {true};
};
if (!_valid || {_values isEqualTo [] && {_entry == "" || {_decimal && {_entry select [count _entry - 1] == "."}}}}) exitWith {
    GVAR(error) = localize LSTRING(invalid);
    GVAR(lastTap) = -1;
};
switch (_field) do {
    case "ear": {
        [_radioId, "setSpatial", _value] call EFUNC(sys_radio,rememberAudio);
        [_radioId, "setSpatial", _value] call EFUNC(sys_data,dataEvent);
    };
    case "speaker": {
        [_radioId, "setStateCritical", ["audioPath", ["TOPAUDIO", "INTAUDIO"] select _value]] call EFUNC(sys_data,dataEvent);
    };
    case "light": {[_radioId, "setState", ["panelLight", _value]] call EFUNC(sys_data,dataEvent)};
    case "clock": {[_radioId, "setState", ["panelZulu", _value]] call EFUNC(sys_data,dataEvent)};
    case "lock": {
        [_radioId, "setState", ["panelLocked", _value]] call EFUNC(sys_data,dataEvent);
        GVAR(menu) = "";
    };
    default {
        HASH_SET(_data,_field,_value);
        [_radioId, "setChannelData", [GVAR(preset), _data]] call EFUNC(sys_data,dataEvent);
        // Entering a key loads it again after ZERO
        if (_field == "TEK" && {PANEL_STATE(_radioId,"zeroized",false)}) then {
            [_radioId, "setStateCritical", ["zeroized", false]] call EFUNC(sys_data,dataEvent);
        };
    };
};
GVAR(field) = "";
GVAR(entry) = "";
