#include "script_component.hpp"
/*
 * Author: TRE contributors
 * Returns the CfgAcreSounds class a receiving radio plays when a transmission starts.
 * The radio's tre_rxSoundType (Civil, Vintage, Modern, Digital; Secure on encrypted channels) picks the sound
 * from the set chosen in the Radio receive sound setting. Without a type, with Classic click or with
 * enhanced audio off it returns the original click.
 *
 * Arguments:
 * 0: Unique Radio ID <STRING>
 * 1: Channel data of the receiver, for a radio with several receivers <HASH> (default: [], the current channel)
 *
 * Return Value:
 * Sound class name <STRING>
 *
 * Example:
 * ["ACRE_PRC152_ID_1"] call tre_sys_radio_fnc_receiveStartSound
 *
 * Public: No
 */

params ["_radioId", ["_channel", []]];
private _type = getText (configFile >> "CfgWeapons" >> _radioId >> "tre_rxSoundType");
private _style = EGVAR(sys_core,rxSoundStyle);
if (_type == "" || {_style == 2} || {!EGVAR(sys_core,enhancedAudio)}) exitWith {"Acre_GenericClickOn"};
if (_channel isEqualTo []) then {
    _channel = [_radioId, "getCurrentChannelData"] call EFUNC(sys_data,dataEvent);
};
if (!isNil "_channel" && {HASH_HASKEY(_channel,"encryption")} && {HASH_GET(_channel,"encryption") isEqualTo 1}) then {_type = "Secure"};
format ["TRE_Rx%1_%2", ["Static", "Tones"] select _style, _type]
