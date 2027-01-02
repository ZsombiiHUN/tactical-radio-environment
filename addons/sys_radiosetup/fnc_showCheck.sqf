#include "script_component.hpp"
/*
 * Author: TRE
 * Zeus: takes the answer to a radio check and shows all answers so far.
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
hint composeText _lines;
nil
