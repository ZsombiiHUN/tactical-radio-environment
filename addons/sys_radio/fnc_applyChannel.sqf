#include "script_component.hpp"
/*
 * Author: mrschick, TRE contributors
 * Sets the channel of a radio, given the way people read it on that radio (tre_api_fnc_setupRadios).
 *
 * Arguments:
 * 0: Radio ID <STRING>
 * 1: Channel, [channel, block], [M1, M2] or frequency (MHz or [MHz, kHz]) <NUMBER, ARRAY>
 *
 * Return Value:
 * None
 *
 * Example:
 * ["ACRE_PRC343_ID_1", [2, 3]] call tre_sys_radio_fnc_applyChannel
 *
 * Public: No
 */

params ["_radio", "_channel"];

private _eventData = if (_channel isEqualType []) then {+_channel} else {[_channel]};
private _receivers = [];

switch ([_radio] call FUNC(getRadioBaseClassname)) do {
    case "ACRE_PRC343": {
        if (count _eventData == 2) then { // set channel and block
            _eventData = (((_eventData select 1) - 1) * 16) + (_eventData select 0) - 1;
        } else { // set channel
            _eventData = (_eventData select 0) - 1;
        };
    };
    case "ACRE_PRC163": {
        if (count _eventData == 2) then { // M1 and M2, 0 leaves one as it is
            private _last = count ([_radio, "getState", "channels"] call EFUNC(sys_data,dataEvent)) - 1;
            _receivers = +([_radio, "getState", "receivers"] call EFUNC(sys_data,dataEvent));
            {
                private _preset = _eventData select _forEachIndex;
                if (_preset >= 1) then {
                    _preset = (floor _preset - 1) min _last;
                    _x set [0, _preset];
                    _x set [3, 0]; // selector on FP
                    _x set [4, _preset];
                };
            } forEach _receivers;
        } else { // the channel in focus
            _eventData = (_eventData select 0) - 1;
        };
    };
    case "ACRE_PRC77": {
        if (count _eventData < 2) then { // set only MHz, insert 0 to nullify KHz
            _eventData pushBack 0;
        } else {
            if (_eventData select 1 > 0) then { // parse KHz if set by user
                _eventData set [1, (floor ((_eventData select 1) / 5) min 19)];
            };
        };
        _eventData set [0, (0 max ((_eventData select 0) - 30))];
    };
    case "ACRE_SEM70": {
        if (count _eventData < 2) then { // set only MHz, insert 0 to nullify KHz
            _eventData pushBack 0;
        } else {
            if (_eventData select 1 > 0) then { // parse KHz if set by user
                _eventData set [1, (round ((_eventData select 1) / 25) min 39)];
            };
        };
        _eventData set [0, (0 max ((_eventData select 0) - 30))];
    };
    default {
        _eventData = (_eventData select 0) - 1;
    };
};

if (_receivers isNotEqualTo []) then {
    // Both receivers together, without sending temporary focus changes
    [_radio, "setStateCritical", ["receivers", _receivers]] call EFUNC(sys_data,dataEvent);
} else {
    [_radio, "setCurrentChannel", _eventData] call EFUNC(sys_data,dataEvent);
};
nil
