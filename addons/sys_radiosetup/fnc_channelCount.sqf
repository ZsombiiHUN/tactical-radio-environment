#include "script_component.hpp"
/*
 * Author: TRE
 * Number of channels a radio has in its preset.
 *
 * Arguments:
 * 0: Radio class <STRING>
 *
 * Return Value:
 * Channels <NUMBER>
 *
 * Example:
 * ["ACRE_PRC152"] call tre_sys_radiosetup_fnc_channelCount
 *
 * Public: No
 */

params ["_class"];

private _preset = [_class, [_class] call EFUNC(sys_data,getRadioPresetName)] call EFUNC(sys_data,getPresetData);
if (isNil "_preset") exitWith {1};
(count HASH_GET(_preset,"channels")) max 1
