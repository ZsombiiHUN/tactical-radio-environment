#include "script_component.hpp"
/*
 * Author: TRE
 * Saves what a personal radio is tuned to, when Remember radio channels and push-to-talk order is on.
 * A choice of the player goes to the profile. A channel set by the mission is only kept until the mission ends, for the
 * radios the player gets after a respawn.
 *
 * Arguments:
 * 0: Radio ID <STRING>
 * 1: Chosen by the player, not by the mission <BOOL> (default: true)
 *
 * Return Value:
 * None
 *
 * Example:
 * ["acre_prc152_id_1"] call tre_sys_radio_fnc_rememberChannel
 *
 * Public: No
 */

params ["_id", ["_byPlayer", true]];
if (!hasInterface || {!EGVAR(sys_core,rememberChannel)} || {acre_player != player} || {!((toLower _id) in ([player] call EFUNC(sys_core,getGear)))}) exitWith {};

private _model = [_id] call FUNC(getRadioBaseClassname);
// Numbers only, fnc_restoreChannel reads them back
private _state = switch (_model) do {
    case "ACRE_PRC163": {
        // Preset, selector and front panel preset of M1, then of M2
        private _values = [];
        {
            _values append [_x select 0, _x select 3, _x select 4];
        } forEach ([_id, "getState", "receivers"] call EFUNC(sys_data,dataEvent));
        _values
    };
    case "ACRE_PRC77": {
        [[_id, "getState", "band"] call EFUNC(sys_data,dataEvent)] + ([_id, "getCurrentChannel"] call EFUNC(sys_data,dataEvent))
    };
    case "ACRE_SEM70": {
        ["manualChannelSelection", "MemorySlotKnobPosition", "MHzKnobPosition", "kHzKnobPosition"] apply {
            [_id, "getState", _x] call EFUNC(sys_data,dataEvent)
        }
    };
    default {[[_id, "getCurrentChannel"] call EFUNC(sys_data,dataEvent)]};
};
// Channel H of the SEM 52 SL is erased when the radio is switched off
if (_model == "ACRE_SEM52SL" && {_state isEqualTo [12]}) exitWith {};

private _key = toLower format ["tre_channel_%1_%2", _model, [_id] call FUNC(radioSlot)];
if (_byPlayer) then {
    GVAR(missionChannels) deleteAt _key;
    profileNamespace setVariable [_key, _state];
    [] call FUNC(saveProfile);
} else {
    GVAR(missionChannels) set [_key, _state];
};
