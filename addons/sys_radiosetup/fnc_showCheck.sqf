#include "script_component.hpp"
/*
 * Author: TRE
 * Zeus: takes the answer to a radio check and shows all answers so far in a window.
 *
 * Arguments:
 * 0: Time is up: show who did not answer <BOOL>
 * 1: Player <OBJECT>
 * 2: Radios, each [text, on, volume, talk key] <ARRAY>
 * 3: [TeamSpeak connected, headset lowered, spectator, blocked reason, radios ready] <ARRAY>
 *
 * Return Value:
 * None
 *
 * Example:
 * [true] call tre_sys_radiosetup_fnc_showCheck
 *
 * Public: No
 */

params [["_late", false, [false]], ["_unit", objNull, [objNull]], ["_radios", [], [[]]], ["_state", [], [[]]]];

private _key = netId _unit;
if (!_late) then {
    // Only answers this Zeus asked for
    if !(_key in GVAR(checks)) exitWith {_key = ""};
    GVAR(checks) set [_key, [_radios, _state]];
};
if (_key == "" && {!_late}) exitWith {};
// Everybody answered: do not open the window again when the Zeus has closed it
if (_late && {(values GVAR(checks)) findIf {_x isEqualTo []} == -1}) exitWith {};

private _lines = [];
private _add = {
    params ["_text", ["_color", "#ffffff"]];
    private _line = text _text;
    _line setAttributes ["color", _color, "align", "left"];
    _lines append [_line, lineBreak];
};
{
    private _player = objectFromNetId _x;
    _y params ["_radios", "_state"];
    private _title = text name _player;
    _title setAttributes ["size", "1.2", "align", "left"];
    _lines append [_title, lineBreak];

    if (isNil "_radios") then {
        if (_late) then {[LLSTRING(check_noAnswer), "#ff6060"] call _add};
    } else {
        _state params ["_connected", "_lowered", "_spectator", "_blocked", "_ready"];
        if (_connected) then {
            [LLSTRING(check_connected), "#80e080"] call _add;
        } else {
            [LLSTRING(check_notConnected), "#ff6060"] call _add;
        };
        if (_lowered) then {[LLSTRING(check_lowered), "#ffc040"] call _add};
        if (_spectator) then {[LLSTRING(check_spectator), "#ffc040"] call _add};
        if (_blocked != "") then {[format [LLSTRING(check_blocked), _blocked], "#ffc040"] call _add};
        if (!_ready) then {[LLSTRING(check_notReady), "#ffc040"] call _add};
        if (_radios isEqualTo []) then {[LLSTRING(check_noRadio), "#ffc040"] call _add};
        {
            _x params ["_text", "_on", "_volume", "_talkKey"];
            private _details = [[LLSTRING(check_off), format [LLSTRING(check_volume), round (100 * _volume)]] select _on];
            if (_talkKey > 0) then {_details pushBack format [LLSTRING(check_key), _talkKey]};
            [format ["%1 (%2)", _text, _details joinString ", "], ["#ffc040", "#ffffff"] select (_on && {_volume > 0})] call _add;
        } forEach _radios;
    };
    _lines pushBack lineBreak;
} forEach GVAR(checks);
_lines deleteAt (count _lines - 1);

// A window of its own: a hint would be under the panels of the Zeus interface
private _unit = (safeZoneH / 48) min (safeZoneW / 0.75 / 87);
private _wide = 0.75 * _unit;
private _display = CHECK_DISPLAY;
if (isNull _display) then {
    private _parent = [findDisplay 312, findDisplay 46] select (isNull findDisplay 312);
    _display = _parent createDisplay "RscDisplayEmpty";
    uiNamespace setVariable [QGVAR(checkDisplay), _display];
    if (isNull _display) exitWith {};
    (_display ctrlCreate ["RscText", IDC_CHECK_BACK]) ctrlSetBackgroundColor COLOR_WINDOW;
    private _title = _display ctrlCreate ["RscText", IDC_CHECK_TITLE];
    _title ctrlSetBackgroundColor COLOR_ACCENT;
    _title ctrlSetText LLSTRING(check_title);
    _title ctrlSetFontHeight (1.25 * _unit);
    _display ctrlCreate ["RscStructuredText", IDC_CHECK_TEXT, _display ctrlCreate ["RscControlsGroupNoHScrollbars", IDC_CHECK_GROUP]];
    private _close = _display ctrlCreate ["RscButton", IDC_CHECK_CLOSE];
    _close ctrlSetBackgroundColor COLOR_BUTTON;
    _close ctrlSetFontHeight (1.05 * _unit);
    _close ctrlSetText localize "str_disp_close";
    _close ctrlAddEventHandler ["ButtonClick", {ctrlParent (_this select 0) closeDisplay 2}];
};
if (isNull _display) exitWith {};

// As high as the text, and a scroll bar from there on
private _text = _display displayCtrl IDC_CHECK_TEXT;
_text ctrlSetPosition [0, 0, 47 * _wide, _unit];
_text ctrlCommit 0;
_text ctrlSetStructuredText composeText _lines;
private _textHeight = ctrlTextHeight _text + 0.5 * _unit;
_text ctrlSetPosition [0, 0, 47 * _wide, _textHeight];
_text ctrlCommit 0;
private _height = _textHeight min (34 * _unit);
private _left = safeZoneX + (safeZoneW - 50 * _wide) / 2;
private _top = safeZoneY + (safeZoneH - _height) / 2 - 3 * _unit;
{
    _x params ["_idc", "_x", "_y", "_w", "_h"];
    private _control = _display displayCtrl _idc;
    _control ctrlSetPosition [_left + _x * _wide, _top + _y, _w * _wide, _h];
    _control ctrlCommit 0;
} forEach [
    [IDC_CHECK_BACK, 0, 0, 50, _height + 5.8 * _unit],
    [IDC_CHECK_TITLE, 0, 0, 50, 1.9 * _unit],
    [IDC_CHECK_GROUP, 1, 2.5 * _unit, 48.5, _height],
    [IDC_CHECK_CLOSE, 38, _height + 3.2 * _unit, 11, 1.9 * _unit]
];
nil
