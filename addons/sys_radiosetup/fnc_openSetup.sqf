#include "script_component.hpp"
/*
 * Author: TRE
 * Opens the radio setup window of a Zeus: who on the left, up to four radios on the right, templates below.
 *
 * Arguments:
 * 0: Object it starts with, objNull for every player <OBJECT>
 *
 * Return Value:
 * None
 *
 * Example:
 * [player] call tre_sys_radiosetup_fnc_openSetup
 *
 * Public: No
 */

params [["_object", objNull, [objNull]]];

if (!isNull SETUP_DISPLAY) exitWith {};
private _parent = [findDisplay 312, findDisplay 46] select (isNull findDisplay 312);
private _display = _parent createDisplay "RscDisplayEmpty";
if (isNull _display) exitWith {};
uiNamespace setVariable [QGVAR(setupDisplay), _display];
GVAR(sidePresets) = createHashMap; // asked again each time, a mission can change them

// 84 x 40 units, smaller on narrow screens
private _unit = (safeZoneH / 48) min (safeZoneW / 0.75 / 87);
private _wide = 0.75 * _unit;
private _left = safeZoneX + (safeZoneW - 84 * _wide) / 2;
private _top = safeZoneY + (safeZoneH - 40 * _unit) / 2;
private _fnc_add = {
    params ["_type", "_idc", "_x", "_y", "_w", "_h", ["_text", ""], ["_tooltip", ""]];
    private _control = _display ctrlCreate [_type, _idc];
    _control ctrlSetPosition [_left + _x * _wide, _top + _y * _unit, _w * _wide, _h * _unit];
    if !(_type in ["RscCheckBox", "RscPictureKeepAspect"]) then {_control ctrlSetFontHeight (1.05 * _unit)};
    if (_text != "") then {_control ctrlSetText _text};
    if (_tooltip != "") then {_control ctrlSetTooltip _tooltip};
    _control ctrlCommit 0;
    _control
};
private _fnc_panel = {
    params ["_idc", "_x", "_y", "_w", "_h", "_color"];
    private _control = ["RscText", _idc, _x, _y, _w, _h] call _fnc_add;
    _control ctrlSetBackgroundColor _color;
    _control
};
// Small grey text above a field
private _fnc_label = {
    params ["_idc", "_x", "_y", "_w", "_text"];
    private _control = ["RscText", _idc, _x - 0.4, _y, _w, 1, _text] call _fnc_add;
    _control ctrlSetFontHeight (0.9 * _unit);
    _control ctrlSetTextColor COLOR_LABEL;
    _control
};
private _fnc_button = {
    private _control = (["RscButton"] + _this) call _fnc_add;
    _control ctrlSetBackgroundColor COLOR_BUTTON;
    _control
};
private _fnc_choices = {
    params ["_control", "_choices"];
    {
        _x params ["_text", "_value"];
        _control lbSetValue [_control lbAdd _text, _value];
    } forEach _choices;
    _control lbSetCurSel 0;
};

[-1, 0, 0, 84, 40, COLOR_WINDOW] call _fnc_panel;
private _title = [-1, 0, 0, 84, 1.9, COLOR_ACCENT] call _fnc_panel;
_title ctrlSetText LLSTRING(setup_title);
_title ctrlSetFontHeight (1.25 * _unit);

// Who
[-1, 1, 2.8, 25, 36.2, COLOR_PANEL] call _fnc_panel;
[-1, 2, 3.1, 23, LLSTRING(setup_who)] call _fnc_label;
private _who = ["RscCombo", IDC_WHO, 2, 4.2, 23, 1.5] call _fnc_add;
private _players = [QGVAR(playerList), IDC_PLAYERS, 2, 6.2, 23, 25.6, "", LLSTRING(setup_players_tooltip)] call _fnc_add;
_players ctrlSetBackgroundColor COLOR_FIELD;
[IDC_COUNT, 2, 32, 23, ""] call _fnc_label;
[IDC_COPY, 2, 33.3, 23, 1.6, LLSTRING(setup_copy), LLSTRING(setup_copy_tooltip)] call _fnc_button;

// Radios, each on a card. fnc_fillRow shows what fits the radio
private _radios = [] call EFUNC(sys_core,getAllRadios);
for "_row" from 0 to MAX_ROWS - 1 do {
    private _y = 2.8 + 6.1 * _row;
    private _idc = IDC_ROW(_row);
    [_idc + ROW_CARD, 27, _y, 56, 5.7, COLOR_PANEL] call _fnc_panel;
    private _number = [_idc + ROW_NUMBER, 27, _y, 1.9, 5.7, COLOR_ACCENT] call _fnc_panel;
    _number ctrlSetText str (_row + 1);
    _number ctrlSetFontHeight (1.3 * _unit);
    ["RscPictureKeepAspect", _idc + ROW_PICTURE, 29.2, _y + 0.5, 6, 4.7] call _fnc_add;

    [-1, 36, _y + 0.2, 13, LLSTRING(label_radio)] call _fnc_label;
    private _radio = ["RscCombo", _idc + ROW_RADIO, 36, _y + 1.2, 13.5, 1.4] call _fnc_add;
    _radio lbAdd LLSTRING(setup_noRadio);
    {
        private _index = _radio lbAdd getText (configFile >> "CfgWeapons" >> _x >> "displayName");
        _radio lbSetData [_index, _x];
        _radio lbSetPicture [_index, getText (configFile >> "CfgWeapons" >> _x >> "picture")];
    } forEach (_radios select 0);
    _radio lbSetCurSel 0;
    [_idc + ROW_LABEL_CHANNEL, 50.5, _y + 0.2, 17, ""] call _fnc_label;
    ["RscCombo", _idc + ROW_CHANNEL, 50.5, _y + 1.2, 17, 1.4] call _fnc_add;
    [_idc + ROW_LABEL_SECOND, 68.5, _y + 0.2, 13.5, ""] call _fnc_label;
    ["RscCombo", _idc + ROW_SECOND, 68.5, _y + 1.2, 13.5, 1.4] call _fnc_add;

    [_idc + ROW_LABEL_WHO, 36, _y + 2.8, 13, LLSTRING(label_who)] call _fnc_label;
    private _rowWho = ["RscCombo", _idc + ROW_WHO, 36, _y + 3.8, 13.5, 1.4, "", LLSTRING(setup_rowWho_tooltip)] call _fnc_add;
    [_rowWho, [[LLSTRING(who_all), WHO_ALL], [LLSTRING(who_leaders), WHO_LEADERS], [LLSTRING(who_members), WHO_MEMBERS]]] call _fnc_choices;
    [_idc + ROW_LABEL_EAR, 50.5, _y + 2.8, 8, LLSTRING(label_ear)] call _fnc_label;
    ["RscCombo", _idc + ROW_EAR, 50.5, _y + 3.8, 8, 1.4, "", LLSTRING(setup_ear_tooltip)] call _fnc_add;
    ["RscCheckBox", _idc + ROW_GROUP, 59, _y + 3.8, 1.4, 1.4, "", LLSTRING(setup_perGroup_tooltip)] call _fnc_add;
    ["RscText", _idc + ROW_LABEL_GROUP, 60.2, _y + 3.8, 8, 1.4, LLSTRING(setup_perGroup), LLSTRING(setup_perGroup_tooltip)] call _fnc_add;
    [_idc + ROW_LABEL_NAME, 68.5, _y + 2.8, 13.5, LLSTRING(label_name)] call _fnc_label;
    (["RscEdit", _idc + ROW_NAME, 68.5, _y + 3.8, 13.5, 1.4, "", LLSTRING(setup_name_tooltip)] call _fnc_add) ctrlSetBackgroundColor COLOR_FIELD;

    _radio setVariable [QGVAR(row), _row];
    _radio ctrlAddEventHandler ["LBSelChanged", {
        params ["_radio"];
        [_radio getVariable QGVAR(row)] call FUNC(fillRow);
    }];
};

// What to do with them
[-1, 27, 27.2, 27.5, 8.5, COLOR_PANEL] call _fnc_panel;
[-1, 28, 27.4, 25.5, LLSTRING(setup_mode)] call _fnc_label;
private _mode = ["RscCombo", IDC_MODE, 28, 28.5, 25.5, 1.4] call _fnc_add;
[_mode, [[LLSTRING(mode_give), MODE_GIVE], [LLSTRING(mode_tune), MODE_TUNE], [LLSTRING(mode_replace), MODE_REPLACE]]] call _fnc_choices;
{
    _x params ["_idc", "_text", "_checked", ["_tooltip", ""]];
    private _y = 30.3 + 1.7 * _forEachIndex;
    (["RscCheckBox", _idc, 28, _y, 1.4, 1.4, "", _tooltip] call _fnc_add) cbSetChecked _checked;
    ["RscText", -1, 29.3, _y, 24.5, 1.4, _text, _tooltip] call _fnc_add;
} forEach [
    [IDC_KEEP, LLSTRING(setup_keep), false, LLSTRING(setup_keep_tooltip)],
    [IDC_KEYS, LLSTRING(setup_keys), true, LLSTRING(setup_keys_tooltip)],
    [IDC_NOTIFY, LLSTRING(setup_notify), true]
];

// Templates
[-1, 55.5, 27.2, 27.5, 8.5, COLOR_PANEL] call _fnc_panel;
[-1, 56.5, 27.4, 25.5, LLSTRING(setup_template)] call _fnc_label;
private _template = ["RscCombo", IDC_TEMPLATE, 56.5, 28.5, 25.5, 1.4] call _fnc_add;
[-1, 56.5, 30.3, 25.5, LLSTRING(label_templateName)] call _fnc_label;
(["RscEdit", IDC_TEMPLATE_NAME, 56.5, 31.4, 25.5, 1.4, "", LLSTRING(setup_templateName_tooltip)] call _fnc_add) ctrlSetBackgroundColor COLOR_FIELD;
[IDC_TEMPLATE_SAVE, 56.5, 33.4, 12.5, 1.5, LLSTRING(setup_save)] call _fnc_button;
[IDC_TEMPLATE_DELETE, 69.5, 33.4, 12.5, 1.5, LLSTRING(setup_delete)] call _fnc_button;

// What will happen, and the buttons
private _forget = [IDC_FORGET, 2, 35.3, 23, 1.6, format [LLSTRING(setup_forget), count GVAR(keptSetups)], LLSTRING(setup_forget_tooltip)] call _fnc_button;
_forget ctrlEnable (GVAR(keptSetups) isNotEqualTo []);
["RscText", IDC_SUMMARY, 26.6, 36.8, 31.5, 2.2] call _fnc_add;
[IDC_CANCEL, 59, 36.8, 9, 2.2, localize "str_disp_cancel"] call _fnc_button;
private _apply = [IDC_APPLY, 69, 36.8, 14, 2.2, LLSTRING(setup_apply)] call _fnc_button;
_apply ctrlSetBackgroundColor COLOR_ACCENT;
_apply ctrlSetFontHeight (1.25 * _unit);

// Who it can be for. Only sides with players
private _scopes = [];
private _marked = (curatorSelected select 0) select {isPlayer _x};
private _crew = (crew _object) select {isPlayer _x};
if (_crew isNotEqualTo []) then {
    _scopes pushBack [(_crew apply {name _x}) joinString ", ", ["players", _crew apply {getPlayerUID _x}]];
};
if (!isNull group _object && {(units _object) findIf {isPlayer _x} != -1}) then {
    _scopes pushBack [format [LLSTRING(who_group), groupId group _object], ["group", group _object]];
};
if (_marked isNotEqualTo []) then {
    _scopes pushBack [format [LLSTRING(who_marked), count _marked], ["players", _marked apply {getPlayerUID _x}]];
};
_scopes pushBack [LLSTRING(who_everyone), ["all", 0]];
{
    _x params ["_side", "_name"];
    if (([] call FUNC(players)) findIf {side group _x == _side} != -1) then {
        _scopes pushBack [_name, ["side", _side]];
    };
} forEach [[west, localize "STR_WEST"], [east, localize "STR_EAST"], [independent, localize "STR_guerrila"], [civilian, localize "STR_Civilian"]];
{_who lbAdd (_x select 0)} forEach _scopes;
_who lbSetCurSel 0;
_display setVariable [QGVAR(scopes), _scopes apply {_x select 1}];

[] call FUNC(fillPlayers);
[] call FUNC(fillTemplates);
// The last setup of this mission is where the next one starts
[GVAR(lastSetup)] call FUNC(writeSetup);

_who ctrlAddEventHandler ["LBSelChanged", {[] call FUNC(fillPlayers)}];
_players ctrlAddEventHandler ["LBSelChanged", {[false] call FUNC(fillPlayers)}];
_template ctrlAddEventHandler ["LBSelChanged", {
    params ["_control", "_index"];
    private _name = _control lbData _index;
    if (_index < 1) exitWith {};
    (([] call FUNC(templates)) select (_control lbValue _index)) params ["", "_setup"];
    (ctrlParent _control displayCtrl IDC_TEMPLATE_NAME) ctrlSetText _name;
    [_setup] call FUNC(writeSetup);
}];
(_display displayCtrl IDC_KEEP) ctrlAddEventHandler ["CheckedChanged", {[] call FUNC(fillSummary)}];
(_display displayCtrl IDC_COPY) ctrlAddEventHandler ["ButtonClick", {[] call FUNC(copyPlayer)}];
(_display displayCtrl IDC_APPLY) ctrlAddEventHandler ["ButtonClick", {[] call FUNC(applyClicked)}];
(_display displayCtrl IDC_CANCEL) ctrlAddEventHandler ["ButtonClick", {SETUP_DISPLAY closeDisplay 2}];
_forget ctrlAddEventHandler ["ButtonClick", {
    params ["_control"];
    ["forget", []] call FUNC(sendRequest);
    _control ctrlSetText format [LLSTRING(setup_forget), 0];
    _control ctrlEnable false;
}];
(_display displayCtrl IDC_TEMPLATE_SAVE) ctrlAddEventHandler ["ButtonClick", {[] call FUNC(saveTemplate)}];
(_display displayCtrl IDC_TEMPLATE_DELETE) ctrlAddEventHandler ["ButtonClick", {[] call FUNC(deleteTemplate)}];
nil
