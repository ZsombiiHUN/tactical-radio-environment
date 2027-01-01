#include "..\script_component.hpp"
/*
 * Author: TRE contributors
 * Transmission event handleMultipleTransmissions: which transmissions the AN/PRC-163 hears. Both channels (M1 and
 * M2) receive at once: each transmission goes to the first channel that can hear it, the channel in focus
 * first (two channels on the same net play it once), and each channel has its own squelch, receive sounds,
 * volume and ear (tre_sys_radio_fnc_filterTransmissions). Like every half duplex radio, it hears nothing while it
 * transmits.
 *
 * Arguments:
 * 0: Radio ID <STRING>
 * 1: Event <STRING>
 * 2: Transmissions reaching the radio, [unit, transmitting radio ID, [signal, dBm], plugin params] <ARRAY>
 * 3: Radio data <HASH>
 *
 * Return Value:
 * Heard transmissions, each with a 5th element [volume, ear, channel label] for its channel <ARRAY>
 *
 * Example:
 * ["ACRE_PRC163_ID_1", "handleMultipleTransmissions", _sources] call tre_sys_data_fnc_transEvent
 *
 * Public: No
 */

params ["_radioId", "", "_radios", "_radioData"];

if !([_radioId] call EFUNC(sys_radio,canUnitReceive)) exitWith { [] };
if (SCRATCH_GET_DEF(_radioId,"PTTDown",false) && {!EGVAR(sys_core,fullDuplex)}) exitWith { [] };

private _receivers = HASH_GET(_radioData,"receivers");
private _focus = HASH_GET(_radioData,"focus");
// Full duplex and spectator radios hear every matching transmission (no squelch or crypto)
private _bypass = EGVAR(sys_core,fullDuplex) || {(toLower _radioId) in ACRE_SPECTATOR_RADIOS};
private _order = [_focus];
for "_i" from 0 to (count _receivers) - 1 do {
    if (_i != _focus) then {_order pushBack _i};
};

private _pending = +_radios;
private _result = [];
{
    private _index = _x;
    private _receiver = _receivers select _index;
    private _key = RECEIVER_KEY(_radioId,_index);
    private _rxData = [_radioId, "getChannelData", _receiver select RX_CHANNEL, _radioData] call FUNC(getChannelData);
    // After ZERO secure (CT) presets cannot decrypt anything (see getCurrentChannelData)
    if (HASH_GET(_radioData,"zeroized") isEqualTo true) then {HASH_SET(_rxData,"TEK",-2)};
    private _frequency = HASH_GET(_rxData,"frequencyRX");
    private _matched = [];
    if ([_index, _frequency] call EFUNC(sys_prc163,isInBand)) then {
        _matched = _pending select {
            private _txData = [_x select 1, "getCurrentChannelData"] call EFUNC(sys_data,dataEvent);
            HASH_GET(_txData,"frequencyTX") == _frequency && {HASH_GET(_txData,"mode") == HASH_GET(_rxData,"mode")}
        };
    };
    private _gain = (_receiver select RX_VOLUME) ^ 3;
    private _ear = _receiver select RX_EAR;
    private _heard = if (_bypass) then {
        _matched
    } else {
        private _squelch = SQUELCH_BASE + HASH_GET(_rxData,"squelch");
        [_radioId, _matched, _rxData, _squelch, _key, [_gain, _ear, _rxData]] call EFUNC(sys_radio,filterTransmissions)
    };
    // Filtering may change signal strength. Deduplicate by transmitter only after this receiver opens.
    private _heardIds = _heard apply {_x select 1};
    _pending = _pending select {!((_x select 1) in _heardIds)};
    private _route = [_gain, _ear, format ["M%1 %2", _index + 1, [(_receiver select RX_CHANNEL) + 1, 2] call CBA_fnc_formatNumber]];
    {
        private _entry = +_x;
        _entry set [4, _route];
        _result pushBack _entry;
    } forEach _heard;
} forEach _order;

_result
