#include "script_component.hpp"
/*
 * Author: TRE
 * Headset volume for a global volume set by ACE hearing, without the attenuation of earplugs and electronic
 * hearing protection. Hearing damage, unconsciousness and other attenuation still apply.
 *
 * Arguments:
 * 0: Global volume <NUMBER>
 *
 * Return Value:
 * Headset volume <NUMBER>
 *
 * Example:
 * [0.5] call tre_sys_core_fnc_hearingGain
 *
 * Public: No
 */
// ACE sends the minimum hearing capability raised to 0.33. Only undo protection
// when this call matches that mix, preserving unrelated API volume overrides.
params ["_volume"];
if (isNil "ace_common_setHearingCapabilityMap" || {isNil "ace_hearing_volume"} ||
    {isNil "ace_hearing_volumeAttenuation"} || {isNil "ace_hearing_unconsciousnessVolume"} ||
    {isNil "ACE_player"} || {missionNamespace getVariable ["ace_hearing_disableVolumeUpdate", false]}) exitWith {_volume};
private _map = ace_common_setHearingCapabilityMap;
if !("ace_hearing" in _map) exitWith {_volume};
private _hearing = ace_hearing_volume;
if (lifeState ACE_player == "INCAPACITATED") then {
    _hearing = _hearing min ace_hearing_unconsciousnessVolume;
};
if ((_map get "ace_hearing") != (_hearing min ace_hearing_volumeAttenuation) ||
    {abs (((selectMin (values _map)) ^ 0.33) - _volume) > 0.00001}) exitWith {_volume};
{
    if !(_x in ["ace_hearing", "ace_hearing_ehp"]) then {
        _hearing = _hearing min _y;
    };
} forEach _map;
(_hearing max 0 min 1) ^ 0.33
