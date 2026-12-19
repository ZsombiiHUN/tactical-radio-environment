#include "script_component.hpp"
/*
 * Author: TRE
 * Applies the saved volume and ear choices to a newly issued personal radio, when Remember radio volume and ear is on.
 *
 * Arguments:
 * 0: Radio ID <STRING>
 * 1: Radio base class <STRING>
 *
 * Return Value:
 * None
 *
 * Example:
 * ["acre_prc163_id_1", "ACRE_PRC163"] call tre_sys_radio_fnc_restoreAudio
 *
 * Public: No
 */
params ["_id", "_model"];
if (!EGVAR(sys_core,rememberRadio)) exitWith {};
private _dual = _model == "ACRE_PRC163";
// Update both receivers together, without sending temporary focus changes.
private _receivers = if (_dual) then {+([_id, "getState", "receivers"] call EFUNC(sys_data,dataEvent))} else {[]};
for "_index" from 0 to ([0, 1] select _dual) do {
    private _prefix = format ["tre_audio_%1_%2_", _model, _index];
    private _volume = profileNamespace getVariable [_prefix + "setVolume", -1];
    private _ear = profileNamespace getVariable [_prefix + "setSpatial", -2];
    if (_volume isEqualType 0 && {_volume >= 0} && {_volume <= 1}) then {
        if (_dual) then {
            (_receivers select _index) set [1, _volume];
        } else {
            [_id, "setVolume", _volume] call EFUNC(sys_data,dataEvent);
        };
        if (_model in ["ACRE_SEM52SL", "ACRE_SEM70"]) then {
            private _knob = if (_model == "ACRE_SEM70") then {round (5 * _volume)} else {round (8 - 8 * _volume)};
            [_id, "setState", ["volumeKnobPosition", _knob]] call EFUNC(sys_data,dataEvent);
        };
    };
    if (_ear in [-1, 0, 1]) then {
        if (_dual) then {
            (_receivers select _index) set [2, _ear];
        } else {
            [_id, "setSpatial", _ear] call EFUNC(sys_data,dataEvent);
        };
    };
};
if (_dual) then {[_id, "setStateCritical", ["receivers", _receivers]] call EFUNC(sys_data,dataEvent)};
