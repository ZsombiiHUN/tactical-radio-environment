#include "script_component.hpp"
// [receiver key, MHz, antenna, squelch, jamming, radio ID (empty for DF), gain, ear]
params ["_sources"];
private _receivers = [];

if (GVAR(receiverActive) && {GVAR(receiver) isEqualTo player}) then {
    private _antenna = [BEACON_ANTENNA, player, eyePos player, vectorDir player, [0, 0, 1]];
    private _jam = -1000;
    if (EGVAR(sys_jamming,enabled) && {([] call EFUNC(sys_jamming,getActiveJammers)) isNotEqualTo []}) then {
        _jam = [QGVAR(df), GVAR(frequency), _antenna, side group player] call EFUNC(sys_jamming,getJammingAt);
    };
    _receivers pushBack [QGVAR(df), GVAR(frequency), _antenna, DF_MIN, _jam, "", 1, 0];
};

// Use the same plain, idle receivers as jammer hiss, including the two ears of a PRC-163.
if (GVAR(radioVolume) <= 0 || {isNull acre_player} || {EGVAR(sys_core,ts3id) == -1}) exitWith {_receivers};
{
    private _radio = _x;
    if (getNumber (configFile >> "CfgWeapons" >> _radio >> "tre_digitalVoiceOnly") != 1
        && {!SCRATCH_GET_DEF(_radio,"PTTDown",false)}
        && {([_radio, "getOnOffState"] call EFUNC(sys_data,dataEvent)) == 1}) then {
        {
            _x params ["_key", "_frequency", "_squelch", "_gain", "_ear"];
            if (_gain > 0 && {_sources findIf {(_x select 1) findIf {abs (_x - _frequency) < 0.0005} >= 0} >= 0}) then {
                private _antennas = [_radio] call EFUNC(sys_components,findAntenna);
                if (_antennas isNotEqualTo []) then {
                    private _jam = [_radio, _frequency] call EFUNC(sys_jamming,getJamming);
                    _receivers pushBack [_key, _frequency, _antennas select 0, _squelch, _jam, _radio, _gain, _ear];
                };
            };
        } forEach ([_radio] call EFUNC(sys_jamming,getIdleReceivers));
    };
} forEach ([] call EFUNC(sys_data,getPlayerRadioList));
_receivers
