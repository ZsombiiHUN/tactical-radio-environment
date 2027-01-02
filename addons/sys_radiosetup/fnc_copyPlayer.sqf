#include "script_component.hpp"
/*
 * Author: TRE
 * Setup window: takes over the radios, channels and ears of the first chosen player who has any.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * None
 *
 * Example:
 * [] call tre_sys_radiosetup_fnc_copyPlayer
 *
 * Public: No
 */

private _chosen = SETUP_DISPLAY getVariable [QGVAR(chosen), []];
private _radios = [];
{
    _radios = (_x getVariable [QEGVAR(sys_data,radioIdList), []]) select {[_x] call EFUNC(sys_data,isRadioInitialized)};
    if (_radios isNotEqualTo []) exitWith {};
} forEach _chosen;
if (_radios isEqualTo []) exitWith {
    [objNull, LLSTRING(copy_nothing)] call BIS_fnc_showCuratorFeedbackMessage;
};

private _rows = (_radios select [0, MAX_ROWS]) apply {
    private _radio = _x;
    private _class = BASE_RADIO(_radio);
    private _number = [_radio, "getCurrentChannel"] call EFUNC(sys_data,dataEvent);
    private _ear = [_radio, "getSpatial"] call EFUNC(sys_data,dataEvent);
    private _channel = switch (_class) do {
        case "ACRE_PRC343": {[(_number % 16) + 1, floor (_number / 16) + 1]};
        case "ACRE_PRC163": {
            private _receivers = [_radio, "getState", "receivers"] call EFUNC(sys_data,dataEvent);
            _ear = _receivers select 0 select 2;
            if (_ear == EAR_LEFT && {(_receivers select 1 select 2) == EAR_RIGHT}) then {_ear = EAR_SPLIT};
            _receivers apply {(_x select 0) + 1}
        };
        case "ACRE_PRC77";
        case "ACRE_SEM70": {
            private _frequency = HASH_GET(([ARR_2(_radio,"getCurrentChannelData")] call EFUNC(sys_data,dataEvent)),"frequencyTX");
            private _digits = [1000, 100] select (_class == "ACRE_PRC77");
            [floor (_frequency + 0.0001), round ((_frequency - floor (_frequency + 0.0001)) * _digits)]
        };
        default {_number + 1};
    };
    [_class, _channel, WHO_ALL, _ear, "", false]
};
private _setup = [] call FUNC(readSetup);
_setup set [0, _rows];
[_setup] call FUNC(writeSetup);
nil
