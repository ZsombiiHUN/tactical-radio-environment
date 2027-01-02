#include "script_component.hpp"
/*
 * Author: TRE
 * The channel some steps further, for a setup that puts each group on its own channel. Starts again at the first one
 * after the last. Radios tuned by frequency stay where they are.
 *
 * Arguments:
 * 0: Radio class <STRING>
 * 1: Channel as in fnc_applyChannel <NUMBER, ARRAY>
 * 2: Steps <NUMBER>
 *
 * Return Value:
 * Channel <NUMBER, ARRAY>
 *
 * Example:
 * ["ACRE_PRC343", [16, 1], 1] call tre_sys_radiosetup_fnc_nextChannel
 *
 * Public: No
 */

params ["_class", "_channel", "_steps"];

if (_class in ["ACRE_PRC77", "ACRE_SEM70"] || {_channel isEqualTo NO_CHANGE}) exitWith {_channel};
private _count = [_class] call FUNC(channelCount);

if (_class == "ACRE_PRC343") exitWith {
    private _number = (((_channel select 1) - 1) * 16 + (_channel select 0) - 1 + _steps) % _count;
    [(_number % 16) + 1, floor (_number / 16) + 1]
};
if (_channel isEqualType []) exitWith {
    _channel params ["_first", "_second"];
    if (_first == NO_CHANGE) exitWith {_channel};
    [((_first - 1 + _steps) % _count) + 1, _second]
};
((_channel - 1 + _steps) % _count) + 1
