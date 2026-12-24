#include "script_component.hpp"
/*
 * Author: TRE
 * Tunes a newly issued personal radio to what fnc_rememberChannel saved for its model and place, when Remember radio
 * channels and push-to-talk order is on. A channel the mission set earlier goes before the one in the profile.
 *
 * Arguments:
 * 0: Radio ID <STRING>
 *
 * Return Value:
 * None
 *
 * Example:
 * ["acre_prc152_id_1"] call tre_sys_radio_fnc_restoreChannel
 *
 * Public: No
 */

params ["_id"];
if (!EGVAR(sys_core,rememberChannel)) exitWith {};

private _model = [_id] call FUNC(getRadioBaseClassname);
private _key = toLower format ["tre_channel_%1_%2", _model, [_id] call FUNC(radioSlot)];
private _state = GVAR(missionChannels) getOrDefault [_key, profileNamespace getVariable [_key, []]];

// The highest value of each number, the lowest is 0
private _limits = switch (_model) do {
    case "ACRE_PRC163": {
        private _last = count ([_id, "getState", "channels"] call EFUNC(sys_data,dataEvent)) - 1;
        [_last, 15, _last, _last, 15, _last]
    };
    case "ACRE_PRC77": {[1, 22, 19]};
    case "ACRE_SEM70": {[1, 9, 49, 39]};
    default {[count ([_id, "getState", "channels"] call EFUNC(sys_data,dataEvent)) - 1]};
};
if (!(_state isEqualType []) || {!(_state isEqualTypeArray _limits)}) exitWith {};
// A preset with fewer channels than last time: stay on the mission's channel instead of tuning to the wrong one
private _index = -1;
if ((_state findIf {_index = _index + 1; _x < 0 || {_x > (_limits select _index)} || {_x != floor _x}}) != -1) exitWith {};

switch (_model) do {
    case "ACRE_PRC163": {
        // Both receivers together, without sending temporary focus changes
        private _receivers = +([_id, "getState", "receivers"] call EFUNC(sys_data,dataEvent));
        {
            _x set [0, _state select (3 * _forEachIndex)];
            _x set [3, _state select (3 * _forEachIndex + 1)];
            _x set [4, _state select (3 * _forEachIndex + 2)];
        } forEach _receivers;
        [_id, "setStateCritical", ["receivers", _receivers]] call EFUNC(sys_data,dataEvent);
    };
    case "ACRE_PRC77": {
        // The frequency is worked out from the band and the knobs
        [_id, "setStateCritical", ["band", _state select 0]] call EFUNC(sys_data,dataEvent);
        [_id, "setCurrentChannel", _state select [1, 2]] call EFUNC(sys_data,dataEvent);
    };
    case "ACRE_SEM70": {
        _state params ["_manual", "_memory", "_mhz", "_khz"];
        [_id, "setState", ["functionKnobPosition", _manual + 1]] call EFUNC(sys_data,dataEvent);
        [_id, "setState", ["MemorySlotKnobPosition", _memory]] call EFUNC(sys_data,dataEvent);
        // The dialled frequency first: it is only tuned in manual selection
        [_id, "setStateCritical", ["manualChannelSelection", 1]] call EFUNC(sys_data,dataEvent);
        [_id, "setCurrentChannel", [_mhz, _khz]] call EFUNC(sys_data,dataEvent);
        if (_manual == 0) then {
            [_id, "setStateCritical", ["manualChannelSelection", 0]] call EFUNC(sys_data,dataEvent);
            [_id, "setCurrentChannel", _memory] call EFUNC(sys_data,dataEvent);
        };
    };
    default {[_id, "setCurrentChannel", _state select 0] call EFUNC(sys_data,dataEvent)};
};
