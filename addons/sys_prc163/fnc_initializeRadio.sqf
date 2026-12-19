#include "script_component.hpp"
/*
 * Author: TRE contributors
 * Initialises the data of a new AN/PRC-163 from a preset: the 99 presets, power on, channel 1 (M1) on preset 1
 * and channel 2 (M2) on preset 2, both with the selector on FP, the default volume, both ears and the headset.
 *
 * Arguments:
 * 0: Radio ID <STRING>
 * 1: Event (initializeComponent) <STRING>
 * 2: [base class, preset name] <ARRAY>
 * 3: Radio data <HASH>
 *
 * Return Value:
 * None
 *
 * Example:
 * ["ACRE_PRC163_ID_1", "initializeComponent", ["ACRE_PRC163", "default"], _radioData] call tre_sys_prc163_fnc_initializeRadio
 *
 * Public: No
 */

params ["_radioId", "", "_eventData", "_radioData"];
_eventData params ["_baseName", "_preset"];
TRACE_2("initializing AN/PRC-163",_radioId,_preset);

private _presetData = [_baseName, _preset] call EFUNC(sys_data,getPresetData);
private _channels = HASH_GET(_presetData,"channels");
private _currentChannels = HASH_GET(_radioData,"channels");
if (isNil "_currentChannels") then {
    _currentChannels = [];
    HASH_SET(_radioData,"channels",_currentChannels);
};
{
    _currentChannels pushBack HASH_COPY(_x);
} forEach _channels;

private _last = (count _channels - 1) max 0;
private _volume = EGVAR(sys_core,defaultRadioVolume);
private _receivers = [];
for "_i" from 0 to RECEIVER_COUNT - 1 do {
    private _channel = _i min _last;
    _receivers pushBack [_channel, _volume, 0, 0, _channel];
};

HASH_SET(_radioData,"receivers",_receivers);
HASH_SET(_radioData,"focus",0);
HASH_SET(_radioData,"radioOn",1);
HASH_SET(_radioData,"audioPath","TOPAUDIO");
HASH_SET(_radioData,"powerSource","BAT");
// Panel settings (see PANEL_STATE)
HASH_SET(_radioData,"panelLight",LIGHT_DEFAULT);
HASH_SET(_radioData,"panelZulu",false);
HASH_SET(_radioData,"panelLocked",false);
HASH_SET(_radioData,"zeroized",false);
