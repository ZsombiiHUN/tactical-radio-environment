#include "script_component.hpp"
/*
 * Author: TRE
 * Setup window: the choices that fit the radio of a row. Names and frequencies are those of the presets the side of the
 * chosen players uses (fnc_sendPresets), which can be others than the Zeus has. Unknown: numbers only.
 *
 * Arguments:
 * 0: Row <NUMBER>
 * 1: Channel to choose, as in fnc_applyChannel <NUMBER, ARRAY> (default: the one chosen now)
 * 2: Ear to choose <NUMBER> (default: the one chosen now)
 *
 * Return Value:
 * None
 *
 * Example:
 * [0, [3, 5], 0] call tre_sys_radiosetup_fnc_fillRow
 *
 * Public: No
 */

params ["_row", "_newChannel", "_newEar"];

private _display = SETUP_DISPLAY;
private _fnc_control = {_display displayCtrl (IDC_ROW(_row) + _this)};
private _radio = ROW_RADIO call _fnc_control;
private _channel = ROW_CHANNEL call _fnc_control;
private _second = ROW_SECOND call _fnc_control;
private _ear = ROW_EAR call _fnc_control;
private _class = _radio lbData lbCurSel _radio;
private _same = _class == (_radio getVariable [QGVAR(class), ""]);
_radio setVariable [QGVAR(class), _class];

private _fnc_value = {[NO_CHANGE, _this lbValue lbCurSel _this] select (lbCurSel _this >= 0)};
// Another radio starts on its first channel
if (isNil "_newChannel") then {
    _newChannel = if (_same) then {[_channel call _fnc_value, _second call _fnc_value]} else {
        switch (_class) do {
            case "ACRE_PRC163": {[1, 2]};
            case "ACRE_PRC77";
            case "ACRE_SEM70": {[30, 0]};
            default {[1, 1]};
        }
    };
};
if (_newChannel isEqualType 0) then {_newChannel = [_newChannel, NO_CHANGE]};
if (isNil "_newEar") then {_newEar = [EAR_KEEP, _ear lbValue lbCurSel _ear] select (_same && {lbCurSel _ear >= 0})};

private _used = _class != "";
{(_x call _fnc_control) ctrlEnable _used} forEach [ROW_CHANNEL, ROW_SECOND, ROW_WHO, ROW_EAR, ROW_GROUP, ROW_NAME];
// An empty card shows only the choice of a radio
{(_x call _fnc_control) ctrlShow _used} forEach [
    ROW_CHANNEL, ROW_SECOND, ROW_WHO, ROW_EAR, ROW_GROUP, ROW_NAME, ROW_NUMBER, ROW_PICTURE,
    ROW_LABEL_CHANNEL, ROW_LABEL_SECOND, ROW_LABEL_WHO, ROW_LABEL_EAR, ROW_LABEL_GROUP, ROW_LABEL_NAME
];
(ROW_CARD call _fnc_control) ctrlSetBackgroundColor ([COLOR_PANEL_EMPTY, COLOR_PANEL] select _used);
{lbClear _x} forEach [_channel, _second, _ear];
[] call FUNC(fillSummary);
if (!_used) exitWith {};
(ROW_PICTURE call _fnc_control) ctrlSetText getText (configFile >> "CfgWeapons" >> _class >> "picture");

// Channel names and frequencies: of the presets the side uses, or else of a radio somebody of that side carries
private _chosen = _display getVariable [QGVAR(chosen), []];
private _sides = _chosen apply {side group _x};
private _data = [];
private _presetName = (GVAR(sidePresets) getOrDefault [str (_sides param [0, sideUnknown]), createHashMap]) getOrDefault [_class, ""];
private _preset = [_class, _presetName] call EFUNC(sys_data,getPresetData);
if (!isNil "_preset") then {
    _data = HASH_GET(_preset,"channels");
} else {
    {
        private _radios = (_x getVariable [QEGVAR(sys_data,radioIdList), []]) select {BASE_RADIO(_x) == _class && {[_x] call EFUNC(sys_data,isRadioInitialized)}};
        if (_radios isNotEqualTo []) exitWith {
            _data = [_radios select 0, "getState", "channels"] call EFUNC(sys_data,dataEvent);
            if (isNil "_data") then {_data = []};
        };
    } forEach (_chosen + (([] call FUNC(players)) select {(side group _x) in _sides}));
};
private _field = getText (configFile >> "CfgWeapons" >> _class >> "tre_channelNameField");
private _count = [_class] call FUNC(channelCount);
private _fnc_presets = {
    private _prefix = _this;
    private _choices = [];
    for "_i" from 0 to _count - 1 do {
        private _parts = [format [_prefix, [_i + 1, 2] call CBA_fnc_formatNumber]];
        if (_i < count _data) then {
            private _preset = _data select _i;
            if (_field != "") then {_parts pushBack (_preset getVariable [_field, ""])};
            private _frequency = _preset getVariable ["frequencyTX", 0];
            if (_frequency isEqualType 0 && {_frequency > 0}) then {_parts pushBack format ["%1 MHz", _frequency toFixed 3]};
        };
        _choices pushBack [(_parts select {_x != ""}) joinString "  ", _i + 1];
    };
    _choices
};
private _fnc_numbers = {
    params ["_from", "_to", "_step", "_format", "_digits"];
    private _choices = [];
    for "_i" from _from to _to step _step do {
        _choices pushBack [format [_format, [_i, _digits] call CBA_fnc_formatNumber], _i];
    };
    _choices
};

private _choices = [];
private _secondChoices = [];
private _label = LLSTRING(label_channel);
private _secondLabel = "";
switch (_class) do {
    case "ACRE_PRC343": {
        _choices = [1, 16, 1, LLSTRING(channel_number), 1] call _fnc_numbers;
        _secondChoices = [1, ceil (_count / 16), 1, LLSTRING(channel_block), 1] call _fnc_numbers;
        _secondLabel = LLSTRING(label_block);
    };
    case "ACRE_PRC163": {
        _choices = "M1  %1" call _fnc_presets;
        _secondChoices = [[LLSTRING(channel_keep2), NO_CHANGE]] + ("M2  %1" call _fnc_presets);
        _label = LLSTRING(label_m1);
        _secondLabel = LLSTRING(label_m2);
    };
    case "ACRE_PRC77": {
        _choices = [30, 75, 1, "%1 MHz", 2] call _fnc_numbers;
        _secondChoices = [0, 95, 5, ".%1", 2] call _fnc_numbers;
        _label = LLSTRING(label_frequency);
        _secondLabel = LLSTRING(label_kHz);
    };
    case "ACRE_SEM70": {
        _choices = [30, 79, 1, "%1 MHz", 2] call _fnc_numbers;
        _secondChoices = [0, 975, 25, ".%1", 3] call _fnc_numbers;
        _label = LLSTRING(label_frequency);
        _secondLabel = LLSTRING(label_kHz);
    };
    default {_choices = "%1" call _fnc_presets};
};
_choices = [[LLSTRING(channel_keep), NO_CHANGE]] + _choices;

private _ears = [[LLSTRING(ear_keep), EAR_KEEP], [LLSTRING(ear_both), EAR_BOTH], [LLSTRING(ear_left), EAR_LEFT], [LLSTRING(ear_right), EAR_RIGHT]];
if (_class == "ACRE_PRC163") then {_ears pushBack [LLSTRING(ear_split), EAR_SPLIT]};

{
    _x params ["_control", "_choices", "_value"];
    private _select = 0;
    {
        private _index = _control lbAdd (_x select 0);
        _control lbSetValue [_index, _x select 1];
        if ((_x select 1) == _value) then {_select = _index};
    } forEach _choices;
    _control ctrlShow (_choices isNotEqualTo []);
    if (_choices isNotEqualTo []) then {_control lbSetCurSel _select};
} forEach [[_channel, _choices, _newChannel select 0], [_second, _secondChoices, _newChannel select 1], [_ear, _ears, _newEar]];

(ROW_LABEL_CHANNEL call _fnc_control) ctrlSetText _label;
(ROW_LABEL_SECOND call _fnc_control) ctrlSetText _secondLabel;

// What this radio does not have
private _canCount = !(_class in ["ACRE_PRC77", "ACRE_SEM70"]);
{(_x call _fnc_control) ctrlEnable _canCount; (_x call _fnc_control) ctrlShow _canCount} forEach [ROW_GROUP, ROW_LABEL_GROUP];
{(_x call _fnc_control) ctrlEnable (_field != ""); (_x call _fnc_control) ctrlShow (_field != "")} forEach [ROW_NAME, ROW_LABEL_NAME];
nil
