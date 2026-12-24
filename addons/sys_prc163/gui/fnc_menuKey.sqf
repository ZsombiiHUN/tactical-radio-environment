#include "..\script_component.hpp"
/*
 * Author: TRE contributors
 * Navigate OPT and PGM or confirm a panel prompt.
 *
 * Arguments:
 * 0: Radio ID <STRING>
 * 1: Key <STRING>
 * 2: Focus <NUMBER>
 * 3: Preset count <NUMBER>
 * 4: Receiver <ARRAY>
 *
 * Return Value:
 * None
 *
 * Example:
 * ["ACRE_PRC163_ID_1", "ENT", 0, 99, [0,1,0,0,0]] call tre_sys_prc163_fnc_menuKey
 *
 * Public: No
 */

params ["_radioId", "_key", "_focus", "_count", "_receiver"];

if (_key == "RIGHT") then {_key = "ENT"};
if (GVAR(error) != "") exitWith {
    if (_key in ["ENT", "CLR", "LEFT"]) then {
        GVAR(error) = "";
        GVAR(entry) = "";
    };
};

private _menu = GVAR(menu);
private _items = [_menu] call FUNC(menuItems);
if (GVAR(field) != "") exitWith {
    [_radioId, _key, _focus, _items select GVAR(cursor)] call FUNC(editField);
};

if (_key == "LEFT" || {_key == "CLR" && {GVAR(entry) == ""}}) exitWith {
    GVAR(entry) = "";
    GVAR(menu) = switch (_menu) do {
        case "audio";
        case "display";
        case "bands";
        case "info": {
            GVAR(cursor) = GVAR(parent);
            "opt"
        };
        case "pgm": {"pick"};
        default {""};
    };
};

if (_menu == "zero") exitWith {
    if (_key == "ENT") then {
        [_radioId, "setStateCritical", ["zeroized", true]] call EFUNC(sys_data,dataEvent);
        GVAR(menu) = "";
    };
};
if (_menu in ["goto", "pick"]) exitWith {
    switch (_key) do {
        case "CLR": {GVAR(entry) = GVAR(entry) select [0, count GVAR(entry) - 1]};
        case "ENT": {
            private _n = parseNumber GVAR(entry);
            if (_n < 1 || {_n > _count}) exitWith {
                GVAR(error) = format [localize LSTRING(presetRange), _count];
            };
            GVAR(entry) = "";
            if (_menu == "goto") then {
                if ((_receiver select RX_SELECTOR) == 0) then {
                    [_radioId, "setCurrentChannel", _n - 1] call EFUNC(sys_data,dataEvent);
                    [_radioId] call EFUNC(sys_radio,rememberChannel);
                } else {
                    GVAR(message) = localize LSTRING(setFP);
                };
                GVAR(menu) = "";
            } else {
                GVAR(preset) = _n - 1;
                GVAR(cursor) = 0;
                GVAR(menu) = "pgm";
            };
        };
        default {
            if (_key in "0123456789" && {count GVAR(entry) < 2}) then {GVAR(entry) = GVAR(entry) + _key};
        };
    };
};
if (_items isEqualTo []) exitWith {
    if (_key == "ENT") then {
        GVAR(menu) = "opt";
        GVAR(cursor) = GVAR(parent);
    };
};
if (_key in ["6", "9"]) exitWith {
    GVAR(cursor) = (GVAR(cursor) + count _items + ([-1, 1] select (_key == "9"))) mod count _items;
};
if (_key != "ENT") exitWith {};
private _item = _items select GVAR(cursor);
private _field = _item select 0;
if (_field in ["audio", "display", "bands", "info"]) exitWith {
    GVAR(parent) = GVAR(cursor);
    GVAR(cursor) = 0;
    GVAR(menu) = _field;
};
if (_menu != "pgm") then {GVAR(preset) = _receiver select RX_CHANNEL};
private _value = switch (_field) do {
    case "ear": {_receiver select RX_EAR};
    case "speaker": {[_radioId, "isExternalAudio"] call EFUNC(sys_data,dataEvent)};
    case "light": {PANEL_STATE(_radioId,"panelLight",LIGHT_DEFAULT)};
    case "clock": {PANEL_STATE(_radioId,"panelZulu",false)};
    case "lock": {false};
    default {
        private _data = [_radioId, "getChannelData", GVAR(preset)] call EFUNC(sys_data,dataEvent);
        HASH_GET(_data,_field)
    };
};
GVAR(field) = _field;
GVAR(lastTap) = -1;
GVAR(choice) = ((_item param [2, []]) find _value) max 0;
GVAR(original) = switch (_field) do {
    case "description": {_value};
    case "frequencyRX";
    case "frequencyTX": {_value toFixed 5};
    case "TEK": {
        if (PANEL_STATE(_radioId,"zeroized",false)) then {"--"} else {str _value}
    };
    default {str _value};
};
