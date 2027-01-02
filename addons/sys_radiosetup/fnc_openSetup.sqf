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

// 75 x 35 units, smaller on narrow screens
private _unit = (safeZoneH / 50) min (safeZoneW / 0.75 / 78);
private _wide = 0.75 * _unit;
private _left = safeZoneX + (safeZoneW - 75 * _wide) / 2;
private _top = safeZoneY + (safeZoneH - 35 * _unit) / 2;
private _fnc_add = {
    params ["_type", "_idc", "_x", "_y", "_w", "_h", ["_text", ""], ["_tooltip", ""]];
    private _control = _display ctrlCreate [_type, _idc];
    _control ctrlSetPosition [_left + _x * _wide, _top + _y * _unit, _w * _wide, _h * _unit];
    if (_type != "RscCheckBox") then {_control ctrlSetFontHeight (1.05 * _unit)};
    if (_text != "") then {_control ctrlSetText _text};
    if (_tooltip != "") then {_control ctrlSetTooltip _tooltip};
    _control ctrlCommit 0;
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

(["RscText", -1, 0, 0, 75, 35] call _fnc_add) ctrlSetBackgroundColor [0.08, 0.08, 0.08, 0.95];
(["RscText", -1, 0, 0, 75, 1.6, LLSTRING(setup_title)] call _fnc_add) ctrlSetBackgroundColor [
    profileNamespace getVariable ["GUI_BCG_RGB_R", 0.13],
    profileNamespace getVariable ["GUI_BCG_RGB_G", 0.54],
    profileNamespace getVariable ["GUI_BCG_RGB_B", 0.21],
    0.9
];

// Who
["RscText", -1, 1, 2.1, 25, 1.2, LLSTRING(setup_who)] call _fnc_add;
private _who = ["RscCombo", IDC_WHO, 1, 3.4, 25, 1.4] call _fnc_add;
private _players = [QGVAR(playerList), IDC_PLAYERS, 1, 5.2, 25, 24, "", LLSTRING(setup_players_tooltip)] call _fnc_add;
_players ctrlSetBackgroundColor [0, 0, 0, 0.4];
["RscText", IDC_COUNT, 1, 29.4, 25, 1.2] call _fnc_add;
["RscButton", IDC_COPY, 1, 30.8, 25, 1.4, LLSTRING(setup_copy), LLSTRING(setup_copy_tooltip)] call _fnc_add;

// Radios
["RscText", -1, 27, 2.1, 14, 1.2, LLSTRING(setup_radio)] call _fnc_add;
["RscText", -1, 41.5, 2.1, 30, 1.2, LLSTRING(setup_channel)] call _fnc_add;
private _radios = [] call EFUNC(sys_core,getAllRadios);
for "_row" from 0 to MAX_ROWS - 1 do {
    private _y = 3.4 + 4 * _row;
    private _idc = IDC_ROW(_row);
    private _radio = ["RscCombo", _idc + ROW_RADIO, 27, _y, 14, 1.4] call _fnc_add;
    _radio lbAdd LLSTRING(setup_noRadio);
    {
        private _index = _radio lbAdd getText (configFile >> "CfgWeapons" >> _x >> "displayName");
        _radio lbSetData [_index, _x];
        _radio lbSetPicture [_index, getText (configFile >> "CfgWeapons" >> _x >> "picture")];
    } forEach (_radios select 0);
    _radio lbSetCurSel 0;
    ["RscCombo", _idc + ROW_CHANNEL, 41.5, _y, 18, 1.4] call _fnc_add;
    ["RscCombo", _idc + ROW_SECOND, 60, _y, 14, 1.4] call _fnc_add;
    private _rowWho = ["RscCombo", _idc + ROW_WHO, 27, _y + 1.6, 14, 1.4, "", LLSTRING(setup_rowWho_tooltip)] call _fnc_add;
    [_rowWho, [[LLSTRING(who_all), WHO_ALL], [LLSTRING(who_leaders), WHO_LEADERS], [LLSTRING(who_members), WHO_MEMBERS]]] call _fnc_choices;
    ["RscCombo", _idc + ROW_EAR, 41.5, _y + 1.6, 8.5, 1.4, "", LLSTRING(setup_ear_tooltip)] call _fnc_add;
    ["RscCheckBox", _idc + ROW_GROUP, 50.3, _y + 1.6, 1.4, 1.4, "", LLSTRING(setup_perGroup_tooltip)] call _fnc_add;
    ["RscText", -1, 51.5, _y + 1.6, 8.5, 1.4, LLSTRING(setup_perGroup)] call _fnc_add;
    ["RscEdit", _idc + ROW_NAME, 60, _y + 1.6, 14, 1.4, "", LLSTRING(setup_name_tooltip)] call _fnc_add;

    _radio setVariable [QGVAR(row), _row];
    _radio ctrlAddEventHandler ["LBSelChanged", {
        params ["_radio"];
        [_radio getVariable QGVAR(row)] call FUNC(fillRow);
    }];
};

// What to do with them
["RscText", -1, 27, 19.8, 12, 1.4, LLSTRING(setup_mode)] call _fnc_add;
private _mode = ["RscCombo", IDC_MODE, 38, 19.8, 36, 1.4] call _fnc_add;
[_mode, [[LLSTRING(mode_give), MODE_GIVE], [LLSTRING(mode_tune), MODE_TUNE], [LLSTRING(mode_replace), MODE_REPLACE]]] call _fnc_choices;
{
    _x params ["_idc", "_text", "_checked", ["_tooltip", ""]];
    private _y = 21.8 + 1.7 * _forEachIndex;
    (["RscCheckBox", _idc, 27, _y, 1.4, 1.4, "", _tooltip] call _fnc_add) cbSetChecked _checked;
    ["RscText", -1, 28.3, _y, 45, 1.4, _text, _tooltip] call _fnc_add;
} forEach [
    [IDC_KEEP, LLSTRING(setup_keep), false, LLSTRING(setup_keep_tooltip)],
    [IDC_KEYS, LLSTRING(setup_keys), true],
    [IDC_NOTIFY, LLSTRING(setup_notify), true]
];

// Templates
["RscText", -1, 27, 27.6, 12, 1.4, LLSTRING(setup_template)] call _fnc_add;
private _template = ["RscCombo", IDC_TEMPLATE, 38, 27.6, 36, 1.4] call _fnc_add;
["RscEdit", IDC_TEMPLATE_NAME, 38, 29.3, 19, 1.4, "", LLSTRING(setup_templateName_tooltip)] call _fnc_add;
["RscButton", IDC_TEMPLATE_SAVE, 57.5, 29.3, 8, 1.4, LLSTRING(setup_save)] call _fnc_add;
["RscButton", IDC_TEMPLATE_DELETE, 66, 29.3, 8, 1.4, LLSTRING(setup_delete)] call _fnc_add;

private _forget = ["RscButton", IDC_FORGET, 1, 33, 25, 1.4, format [LLSTRING(setup_forget), count GVAR(keptSetups)], LLSTRING(setup_forget_tooltip)] call _fnc_add;
_forget ctrlEnable (GVAR(keptSetups) isNotEqualTo []);
["RscButton", IDC_CANCEL, 48, 33, 10, 1.4, localize "str_disp_cancel"] call _fnc_add;
["RscButton", IDC_APPLY, 59, 33, 15, 1.4, LLSTRING(setup_apply)] call _fnc_add;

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
(_display displayCtrl IDC_COPY) ctrlAddEventHandler ["ButtonClick", {[] call FUNC(copyPlayer)}];
(_display displayCtrl IDC_APPLY) ctrlAddEventHandler ["ButtonClick", {[] call FUNC(applyClicked)}];
(_display displayCtrl IDC_CANCEL) ctrlAddEventHandler ["ButtonClick", {SETUP_DISPLAY closeDisplay 2}];
_forget ctrlAddEventHandler ["ButtonClick", {
    params ["_control"];
    ["forget", []] call FUNC(sendRequest);
    _control ctrlSetText format [LLSTRING(setup_forget), 0];
    _control ctrlEnable false;
}];
(_display displayCtrl IDC_TEMPLATE_SAVE) ctrlAddEventHandler ["ButtonClick", {
    private _name = trim ctrlText (SETUP_DISPLAY displayCtrl IDC_TEMPLATE_NAME);
    if (_name == "") exitWith {[objNull, LLSTRING(template_noName)] call BIS_fnc_showCuratorFeedbackMessage};
    private _own = (profileNamespace getVariable [TEMPLATES_KEY, []]) select {(_x select 0) != _name};
    _own pushBack [_name, [] call FUNC(readSetup)];
    profileNamespace setVariable [TEMPLATES_KEY, _own];
    saveProfileNamespace;
    [_name] call FUNC(fillTemplates);
}];
(_display displayCtrl IDC_TEMPLATE_DELETE) ctrlAddEventHandler ["ButtonClick", {
    private _name = trim ctrlText (SETUP_DISPLAY displayCtrl IDC_TEMPLATE_NAME);
    profileNamespace setVariable [TEMPLATES_KEY, (profileNamespace getVariable [TEMPLATES_KEY, []]) select {(_x select 0) != _name}];
    saveProfileNamespace;
    [] call FUNC(fillTemplates);
}];
nil
