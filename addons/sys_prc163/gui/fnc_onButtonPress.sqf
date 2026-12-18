#include "..\script_component.hpp"
/*
 * Author: TRE contributors
 * A control of the AN/PRC-163 panel was clicked.
 * - VOL (left knob): volume of the channel in focus up, right click down; right click at the lowest step powers
 *   off, a click powers on.
 * - PRE (right knob): preset selector FP, 1-15 (click next, right click previous). On FP the keypad tunes.
 * - LEFT / RIGHT (bottom arrows): focus channel 1 (M1) or 2 (M2). Volume, ear and selector belong to each channel.
 * - 0-9, ENT, CLR: on FP, type a preset number and enter it. + and -: next and previous preset on FP.
 * - LCD (display): click cycles the headset ear of the channel in focus, right click toggles the loudspeaker.
 * The panel is locked while the radio transmits.
 *
 * Arguments:
 * 0: Control <STRING>
 * 1: Mouse button (0 left, 1 right) <NUMBER> (default: 0)
 *
 * Return Value:
 * Handled <BOOL>
 *
 * Example:
 * ["PRE", 0] call tre_sys_prc163_fnc_onButtonPress
 *
 * Public: No
 */

params ["_key", ["_button", 0]];

private _radioId = GVAR(currentRadioId);
if (_radioId isEqualTo "" || {isNull PANEL_DISPLAY}) exitWith {false};
if (_radioId == ACRE_BROADCASTING_RADIOID) exitWith {false};

private _on = [_radioId, "getOnOffState"] call EFUNC(sys_data,dataEvent);
private _receivers = +([_radioId, "getState", "receivers"] call EFUNC(sys_data,dataEvent));
private _focus = [_radioId, "getState", "focus"] call EFUNC(sys_data,dataEvent);
private _count = PRESET_COUNT min count ([_radioId, "getState", "channels"] call EFUNC(sys_data,dataEvent));
private _limit = SELECTOR_POSITIONS min _count;
private _receiver = _receivers select _focus;
private _direction = [1, -1] select (_button == 1);
private _onFP = (_receiver select RX_SELECTOR) == 0;
GVAR(message) = "";

["Acre_GenericClick", [0, 0, 0], [0, 0, 0], 0.6, false] call EFUNC(sys_sounds,playSound);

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
            GVAR(entry) = "";
        } else {
            [_radioId, "setVolume", _volume min 1] call EFUNC(sys_data,dataEvent);
        };
    };
    [] call FUNC(render);
    true
};
if (_on == 0) exitWith {true};

switch (_key) do {
    case "LEFT";
    case "RIGHT": {
        private _index = parseNumber (_key == "RIGHT");
        if (_index != _focus) then {
            [_radioId, "setStateCritical", ["focus", _index]] call EFUNC(sys_data,dataEvent);
        };
        GVAR(entry) = "";
    };
    case "PRE": {
        private _selector = (((_receiver select RX_SELECTOR) + _direction) max 0) min _limit;
        _receiver set [RX_SELECTOR, _selector];
        _receiver set [RX_CHANNEL, [_selector - 1, _receiver select RX_FP] select (_selector == 0)];
        [_radioId, "setStateCritical", ["receivers", _receivers]] call EFUNC(sys_data,dataEvent);
        GVAR(entry) = "";
    };
    case "+";
    case "-": {
        if (_onFP) then {
            private _step = [1, -1] select (_key == "-");
            [_radioId, "setCurrentChannel", ((_receiver select RX_CHANNEL) + _count + _step) mod _count] call EFUNC(sys_data,dataEvent);
            GVAR(entry) = "";
        } else {
            GVAR(message) = localize LSTRING(setFP);
        };
    };
    case "ENT": {
        if (_onFP) then {
            if (GVAR(entry) != "") then {
                private _preset = parseNumber GVAR(entry);
                if (_preset >= 1 && {_preset <= _count}) then {
                    [_radioId, "setCurrentChannel", _preset - 1] call EFUNC(sys_data,dataEvent);
                } else {
                    GVAR(message) = format [localize LSTRING(presetRange), _count];
                };
                GVAR(entry) = "";
            };
        } else {
            GVAR(message) = localize LSTRING(setFP);
        };
    };
    case "CLR": {
        GVAR(entry) = "";
    };
    case "LCD": {
        if (_button == 1) then {
            private _speaker = [_radioId, "isExternalAudio"] call EFUNC(sys_data,dataEvent);
            [_radioId, "setStateCritical", ["audioPath", ["INTAUDIO", "TOPAUDIO"] select _speaker]] call EFUNC(sys_data,dataEvent);
        } else {
            // Both ears, right, left
            [_radioId, "setSpatial", (((_receiver select RX_EAR) + 2) mod 3) - 1] call EFUNC(sys_data,dataEvent);
        };
    };
    default {
        // Digits
        if (_onFP) then {
            if (count GVAR(entry) < count str PRESET_COUNT) then {
                GVAR(entry) = GVAR(entry) + _key;
            };
        } else {
            GVAR(message) = localize LSTRING(setFP);
        };
    };
};

[] call FUNC(render);
true
