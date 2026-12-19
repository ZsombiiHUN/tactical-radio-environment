#include "script_component.hpp"
/*
 * Author: TRE
 * Converts a selectable voice curve scale (0.1 whisper ... 1.3 yell) into the speech level at 1 m in dBA.
 * Values between the table points are interpolated; custom curves outside the table are extrapolated and clamped.
 *
 * Arguments:
 * 0: Voice curve scale <NUMBER>
 *
 * Return Value:
 * Speech level at 1 m (dBA) <NUMBER>
 *
 * Example:
 * [0.7] call tre_sys_core_fnc_aiHearingVoiceLevel
 *
 * Public: No
 */

params [["_scale", 0.7, [0]]];

private _levels = AI_HEARING_VOICE_LEVELS;
private _last = count _levels - 1;
private _i = 1;
while {_i < _last && {_scale > ((_levels select _i) select 0)}} do {
    _i = _i + 1;
};

(_levels select (_i - 1)) params ["_scale0", "_level0"];
(_levels select _i) params ["_scale1", "_level1"];

(linearConversion [_scale0, _scale1, _scale, _level0, _level1, false]) max 30 min 90
