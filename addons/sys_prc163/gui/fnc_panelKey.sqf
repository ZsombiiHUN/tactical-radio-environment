#include "..\script_component.hpp"
/*
 * Author: TRE contributors
 * Dispatch a physical control independently of the dialog.
 *
 * Arguments:
 * 0: Radio ID <STRING>
 * 1: Key <STRING>
 * 2: Mouse button <NUMBER> (default: 0)
 *
 * Return Value:
 * None
 *
 * Example:
 * ["ACRE_PRC163_ID_1", "3"] call tre_sys_prc163_fnc_panelKey
 *
 * Public: No
 */

params ["_radioId", "_key", ["_button", 0]];

private _on = [_radioId, "getOnOffState"] call EFUNC(sys_data,dataEvent);
private _receivers = +([_radioId, "getState", "receivers"] call EFUNC(sys_data,dataEvent));
private _focus = [_radioId, "getState", "focus"] call EFUNC(sys_data,dataEvent);
private _count = PRESET_COUNT min count ([_radioId, "getState", "channels"] call EFUNC(sys_data,dataEvent));
private _limit = SELECTOR_POSITIONS min _count;
private _receiver = _receivers select _focus;
private _direction = [1, -1] select (_button == 1);
private _onFP = (_receiver select RX_SELECTOR) == 0;
if (_key == "VOL") exitWith {
    private _volume = _receiver select RX_VOLUME;
    if (_on == 0) then {
        if (_direction > 0) then {
            [_radioId, "setOnOffState", 1] call EFUNC(sys_data,dataEvent);
            if (_volume < 0.1) then {[_radioId, "setVolume", 0.1] call EFUNC(sys_data,dataEvent)};
        };
    } else {
        _volume = round (_volume * 10 + _direction) / 10;
        if (_volume < 0.1) then {
            [_radioId, "setOnOffState", 0] call EFUNC(sys_data,dataEvent);
        } else {
            [_radioId, "setVolume", _volume min 1] call EFUNC(sys_radio,rememberAudio);
            [_radioId, "setVolume", _volume min 1] call EFUNC(sys_data,dataEvent);
        };
    };
};
if (_on == 0) exitWith {};

if (PANEL_STATE(_radioId,"panelLocked",false)) then {
    if (GVAR(unlock) && {_key == "ENT"}) then {
        [_radioId, "setState", ["panelLocked", false]] call EFUNC(sys_data,dataEvent);
        _key = "";
    };
    GVAR(unlock) = _key == "CLR";
    if !(_key in ["LEFT", "RIGHT", "PRE"]) then {_key = ""};
};
if (_key == "") exitWith {};
GVAR(message) = "";
if (GVAR(menu) != "" && {_key != "PRE"}) exitWith {
    [_radioId, _key, _focus, _count, _receiver] call FUNC(menuKey);
};

private _preset = _receiver select RX_CHANNEL;
switch (_key) do {
    case "LEFT";
    case "RIGHT": {
        private _index = parseNumber (_key == "RIGHT");
        if (_index != _focus) then {
            [_radioId, "setStateCritical", ["focus", _index]] call EFUNC(sys_data,dataEvent);
        };
    };
    case "PRE": {
        private _selector = (((_receiver select RX_SELECTOR) + _direction) max 0) min _limit;
        _receiver set [RX_SELECTOR, _selector];
        _receiver set [RX_CHANNEL, [_selector - 1, _receiver select RX_FP] select (_selector == 0)];
        [_radioId, "setStateCritical", ["receivers", _receivers]] call EFUNC(sys_data,dataEvent);
        [_radioId] call EFUNC(sys_radio,rememberChannel);
    };
    case "6";
    case "9";
    case "+";
    case "-": {
        if (_onFP) then {
            private _step = [1, -1] select (_key in ["-", "9"]);
            [_radioId, "setCurrentChannel", ((_receiver select RX_CHANNEL) + _count + _step) mod _count] call EFUNC(sys_data,dataEvent);
            [_radioId] call EFUNC(sys_radio,rememberChannel);
        } else {
            GVAR(message) = localize LSTRING(setFP);
        };
    };
    case "0": {GVAR(page) = (GVAR(page) + 1) mod 3};
    case "1": {GVAR(message) = localize LSTRING(unavailable)};
    case "2": {
        [_radioId, "setState", ["panelLight", (PANEL_STATE(_radioId,"panelLight",LIGHT_DEFAULT) + 1) mod 3]] call EFUNC(sys_data,dataEvent);
    };
    case "3";
    case "4": {
        private _data = [_radioId, "getChannelData", _preset] call EFUNC(sys_data,dataEvent);
        if (_key == "3") then {
            HASH_SET(_data,"encryption",1 - HASH_GET(_data,"encryption"));
        } else {
            private _id = format ["%1:%2", _radioId, _preset];
            private _sql = HASH_GET(_data,"squelch");
            if (_sql > 0) then {
                GVAR(lastSQL) set [_id, _sql];
                _sql = 0;
            } else {
                _sql = GVAR(lastSQL) getOrDefault [_id, 3];
            };
            HASH_SET(_data,"squelch",_sql);
        };
        [_radioId, "setChannelData", [_preset, _data]] call EFUNC(sys_data,dataEvent);
    };
    case "5": {GVAR(menu) = "zero"};
    case "7": {
        GVAR(menu) = "opt";
        GVAR(cursor) = 0;
    };
    case "8": {GVAR(menu) = "pick"};
    case "ENT": {
        if (_onFP) then {
            GVAR(menu) = "goto";
        } else {
            GVAR(message) = localize LSTRING(setFP);
        };
    };
};
