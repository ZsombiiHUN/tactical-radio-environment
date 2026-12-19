#include "..\script_component.hpp"
/*
 * Author: TRE contributors
 * Data event getReceiveChannelData (multi-channel radios, tre_sys_radio_fnc_receiverCount): the data of the preset of
 * every channel (R/T), [] for a channel whose preset is out of its band.
 *
 * Arguments:
 * 0: Radio ID <STRING>
 * 1: Event <STRING>
 * 2: Event data <ANY>
 * 3: Radio data <HASH>
 *
 * Return Value:
 * Channel data per channel <ARRAY>
 *
 * Example:
 * ["ACRE_PRC163_ID_1", "getReceiveChannelData"] call tre_sys_data_fnc_dataEvent
 *
 * Public: No
 */

params ["_radioId", "", "", "_radioData"];

private _receivers = HASH_GET(_radioData,"receivers");
private _zeroized = HASH_GET(_radioData,"zeroized") isEqualTo true;
private _result = [];
{
    private _data = [_radioId, "getChannelData", _x select RX_CHANNEL, _radioData] call FUNC(getChannelData);
    // After ZERO secure (CT) presets cannot decrypt anything (see getCurrentChannelData)
    if (_zeroized) then {HASH_SET(_data,"TEK",-2)};
    private _key = RECEIVER_KEY(_radioId,_forEachIndex);
    private _audio = [_key, (_x select RX_VOLUME) ^ 3, _x select RX_EAR];
    HASH_SET(_data,"receiverAudio",_audio);
    _result pushBack ([[], _data] select ([_forEachIndex, HASH_GET(_data,"frequencyRX")] call EFUNC(sys_prc163,isInBand)));
} forEach _receivers;
_result
