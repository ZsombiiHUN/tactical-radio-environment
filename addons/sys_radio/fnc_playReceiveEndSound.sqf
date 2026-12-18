#include "script_component.hpp"
/*
 * Author: TRE contributors
 * Plays the sound a receiving radio makes when a transmission ends: the squelch tail (short noise burst)
 * on analog channels when TRE's enhanced audio is on, otherwise the click.
 * Channels with encryption turned on are digital and have no squelch tail.
 *
 * Arguments:
 * 0: Unique Radio ID <STRING>
 * 1: Volume <NUMBER>
 * 2: Receiver sound info [volume, ear, channel data] of a radio with several receivers, see
 *    fnc_filterTransmissions <ARRAY> (default: [], the radio's own)
 *
 * Return Value:
 * None
 *
 * Example:
 * ["ACRE_PRC343_ID_1", 0.5] call tre_sys_radio_fnc_playReceiveEndSound
 *
 * Public: No
 */

params ["_radioId", "_volume"];

private _sound = "Acre_GenericClickOff";
if (EGVAR(sys_core,enhancedAudio) && {EGVAR(sys_core,squelchTail)}) then {
    private _channel = (_this param [2, []]) param [2, []];
    if (_channel isEqualTo []) then {
        _channel = [_radioId, "getCurrentChannelData"] call EFUNC(sys_data,dataEvent);
    };
    private _encryption = 0;
    if (!isNil "_channel") then {
        if (HASH_HASKEY(_channel,"encryption")) then {
            _encryption = HASH_GET(_channel,"encryption");
        };
    };
    // Analog FM receivers close their squelch with a burst of noise; digital voice simply stops
    private _digitalOnly = getNumber (configFile >> "CfgWeapons" >> _radioId >> "tre_digitalVoiceOnly") == 1;
    if (_encryption isNotEqualTo 1 && {!_digitalOnly}) then {
        _sound = "TRE_SquelchTail";
    };
};

private _args = [_radioId, _sound, [0, 0, 0], [0, 1, 0], _volume];
private _audio = _this param [2, []];
if (_audio isNotEqualTo []) then {_args pushBack (_audio select 1)};
_args call FUNC(playRadioSound);
