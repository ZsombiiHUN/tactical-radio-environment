#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Sets the global volume of the output from TRE. 1 is normal, 0 is silent
 *
 * Arguments:
 * 0: Volume between 0 and 1 <NUMBER>
 *
 * Return Value:
 * Volume <NUMBER>
 *
 * Example:
 * [0.05] call tre_api_fnc_setGlobalVolume;
 *
 * Public: Yes
 */

params [
    ["_volume", 1, [1]]
];

_volume = ((_volume min 1) max 0);

EGVAR(sys_core,globalVolume) = _volume;
EGVAR(sys_core,headsetGain) = [_volume] call EFUNC(sys_core,hearingGain);
EGVAR(sys_core,speaking_cache_valid) = false; // radio volumes are cached, refresh them for transmissions already playing

_volume
