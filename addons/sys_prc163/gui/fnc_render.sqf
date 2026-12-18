#include "..\script_component.hpp"
/*
 * Author: TRE contributors
 * Draws the AN/PRC-163 display: crossband and clock, volume/ear/audio path of the channel in focus, its preset and
 * frequency, its status (RX, TX, BAND), the other channel, and the selector or keypad entry.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * None
 *
 * Example:
 * [] call tre_sys_prc163_fnc_render
 *
 * Public: No
 */

disableSerialization;
private _display = PANEL_DISPLAY;
private _radioId = GVAR(currentRadioId);
if (isNull _display || {_radioId isEqualTo ""}) exitWith {};

private _on = ([_radioId, "getOnOffState"] call EFUNC(sys_data,dataEvent)) == 1;
(_display displayCtrl IDC_LCD_BACKLIGHT) ctrlShow _on;
private _bar = _display displayCtrl IDC_LCD_VOLUME;
_bar ctrlShow _on;
if (!_on) exitWith {
    for "_i" from 0 to LCD_ROWS - 1 do {
        (_display displayCtrl (IDC_ROW_FIRST + _i)) ctrlSetText "";
    };
};

private _receivers = [_radioId, "getState", "receivers"] call EFUNC(sys_data,dataEvent);
private _focus = [_radioId, "getState", "focus"] call EFUNC(sys_data,dataEvent);
private _speaker = [_radioId, "isExternalAudio"] call EFUNC(sys_data,dataEvent);
private _transmitting = SCRATCH_GET_DEF(_radioId,"PTTDown",false);
private _txReceiver = SCRATCH_GET_DEF(_radioId,"txReceiver",-1);

// [preset, data, status] of a channel
private _channelInfo = {
    params ["_index"];
    private _preset = (_receivers select _index) select RX_CHANNEL;
    private _data = [_radioId, "getChannelData", _preset] call EFUNC(sys_data,dataEvent);
    private _key = RECEIVER_KEY(_radioId,_index);
    private _status = switch (true) do {
        case (_transmitting && {_txReceiver == _index}): {"TX"};
        case (!([_index, HASH_GET(_data,"frequencyRX")] call FUNC(isInBand))): {"BAND"};
        case (SCRATCH_GET_DEF(_key,"rxSquelchOpen",false)): {"RX"};
        default {"--"};
    };
    [_preset, _data, _status]
};

private _receiver = _receivers select _focus;
private _other = 1 - _focus;
([_focus] call _channelInfo) params ["_preset", "_data", "_status"];
([_other] call _channelInfo) params ["_otherPreset", "_otherData", "_otherStatus"];
private _glass = _display displayCtrl IDC_LCD_BACKLIGHT;
_bar ctrlSetPositionW ((ctrlPosition _glass select 2) * 22 / 160 * (_receiver select RX_VOLUME));
_bar ctrlCommit 0;
private _selector = _receiver select RX_SELECTOR;
private _ears = ["L", "B", "R"] select ((_receiver select RX_EAR) + 1);

private _bottom = if (GVAR(entry) != "") then {
    format ["GO TO  %1_", GVAR(entry)]
} else {
    private _message = GVAR(message);
    if (_message == "") then {
        _message = if (_selector == 0) then {"FP"} else {format ["PRE %1", _selector]};
    };
    format ["%1 %2", _message, ["HDST", "SPKR"] select _speaker]
};

private _rows = [
    [dayTime, "HH:MM:SS"] call BIS_fnc_timeToString,
    _ears,
    format ["%1-%2", [_preset + 1, 2] call CBA_fnc_formatNumber, HASH_GET(_data,"description") select [0, 10]],
    format ["%1 VOC %2 -- --", ["LOS", "SEC"] select (HASH_GET(_data,"encryption") == 1), HASH_GET(_data,"modulation")],
    format ["%1 %2 %3", [_otherPreset + 1, 2] call CBA_fnc_formatNumber, HASH_GET(_otherData,"frequencyRX") toFixed 3, _otherStatus],
    _bottom,
    format ["%1 MHz", HASH_GET(_data,"frequencyRX") toFixed 3],
    _status,
    ["PT", "CT"] select (HASH_GET(_data,"encryption") == 1),
    ["PT", "CT"] select (HASH_GET(_otherData,"encryption") == 1),
    format ["M%1", _focus + 1],
    format ["M%1", _other + 1]
];
{
    (_display displayCtrl (IDC_ROW_FIRST + _forEachIndex)) ctrlSetText _x;
} forEach _rows;
