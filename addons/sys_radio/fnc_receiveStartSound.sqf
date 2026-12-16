#include "script_component.hpp"

params ["_radioId"];
private _type = getText (configFile >> "CfgWeapons" >> _radioId >> "tre_rxSoundType");
private _style = EGVAR(sys_core,rxSoundStyle);
if (_type == "" || {_style == 2} || {!EGVAR(sys_core,enhancedAudio)}) exitWith {"Acre_GenericClickOn"};
private _channel = [_radioId, "getCurrentChannelData"] call EFUNC(sys_data,dataEvent);
if (!isNil "_channel" && {HASH_HASKEY(_channel,"encryption")} && {HASH_GET(_channel,"encryption") isEqualTo 1}) then {_type = "Secure"};
format ["TRE_Rx%1_%2", ["Static", "Tones"] select _style, _type]
