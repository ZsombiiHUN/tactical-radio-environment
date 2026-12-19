#include "..\script_component.hpp"
/*
 * Author: TRE contributors
 * Data event getCurrentChannelData: the data of the preset the radio is on: the channel a remote player transmits
 * on (announced with the voice, tre_sys_core_fnc_decodeRadioId), the channel this machine transmits on while
 * keyed, otherwise the channel (M1/M2) in focus. Receiving uses every channel (getReceiveChannelData).
 *
 * Arguments:
 * 0: Radio ID <STRING>
 * 1: Event <STRING>
 * 2: Event data <ANY>
 * 3: Radio data <HASH>
 *
 * Return Value:
 * Channel data <HASH>
 *
 * Example:
 * ["ACRE_PRC163_ID_1", "getCurrentChannelData"] call tre_sys_data_fnc_dataEvent
 *
 * Public: No
 */

params ["_radioId", "", "", "_radioData"];

private _receivers = HASH_GET(_radioData,"receivers");
private _preset = SCRATCH_GET_DEF(_radioId,"remoteTxChannel",-1);
if (_preset < 0) then {
    private _index = HASH_GET(_radioData,"focus");
    if (SCRATCH_GET_DEF(_radioId,"PTTDown",false)) then {
        _index = SCRATCH_GET_DEF(_radioId,"txReceiver",_index);
    };
    _preset = (_receivers select _index) select RX_CHANNEL;
};
private _data = [_radioId, "getChannelData", _preset, _radioData] call FUNC(getChannelData);
// After ZERO the radio has no key: secure (CT) transmissions match no receiver. -1 here and -2 in
// getReceiveChannelData, so two zeroized radios do not match each other either.
if (HASH_GET(_radioData,"zeroized") isEqualTo true) then {HASH_SET(_data,"TEK",-1)};
_data
