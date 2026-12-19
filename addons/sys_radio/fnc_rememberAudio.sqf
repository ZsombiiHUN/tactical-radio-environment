#include "script_component.hpp"
/*
 * Author: TRE
 * Saves the player's volume or ear choice for a personal radio model (PRC-163: per receiver), when
 * Remember radio volume and ear is on.
 *
 * Arguments:
 * 0: Radio ID <STRING>
 * 1: Event, "setVolume" or "setSpatial" <STRING>
 * 2: Value <NUMBER>
 *
 * Return Value:
 * None
 *
 * Example:
 * ["acre_prc152_id_1", "setVolume", 0.8] call tre_sys_radio_fnc_rememberAudio
 *
 * Public: No
 */
// Called only by local controls, never by replicated events or mission setters.
params ["_id", "_event", "_value"];
if (!EGVAR(sys_core,rememberRadio) || {acre_player != player} || {!((toLower _id) in ([player] call EFUNC(sys_core,getGear)))}) exitWith {};
private _model = [_id] call FUNC(getRadioBaseClassname);
// Several handhelds turn off at the bottom detent.
if (_event == "setVolume" && {_value < 0.1} && {_model in ["ACRE_PRC343", "ACRE_PRC148", "ACRE_BF888S"]}) exitWith {};
private _index = 0;
if (_model == "ACRE_PRC163") then {
    _index = [_id, "getState", "focus"] call EFUNC(sys_data,dataEvent);
};
private _key = format ["tre_audio_%1_%2_%3", _model, _index, _event];
profileNamespace setVariable [_key, _value];
// Coalesce knob turns into one profile write.
if (isNil QGVAR(audioSavePending)) then {
    GVAR(audioSavePending) = true;
    [{saveProfileNamespace; GVAR(audioSavePending) = nil}, [], 2] call CBA_fnc_waitAndExecute;
};
