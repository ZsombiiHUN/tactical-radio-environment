#include "script_component.hpp"
/*
 * Author: TRE contributors
 * Reads the player's radios once for all transmissions. Copies plain values: channel data is a new game object on every
 * request.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * None
 *
 * Example:
 * [] call tre_sys_report_fnc_updateReceivers
 *
 * Public: No
 */

GVAR(receivers) = ([] call EFUNC(sys_data,getPlayerRadioList)) apply {
    private _rxId = _x;
    // A radio with several receivers keeps one list of heard transmissions per receiver
    private _keys = [_rxId];
    for "_i" from 0 to ([_rxId] call EFUNC(sys_radio,receiverCount)) - 1 do {
        _keys pushBack format ["%1#rx%2", _rxId, _i];
    };
    [
        _rxId,
        (([_rxId] call EFUNC(sys_radio,getReceiveChannelData)) apply { [_x, false] call FUNC(readChannel) }) - [[]],
        ([_rxId, "getOnOffState"] call EFUNC(sys_data,dataEvent)) isEqualTo 1,
        [_rxId, "getVolume"] call EFUNC(sys_data,dataEvent),
        _keys
    ]
};
GVAR(receiversTime) = diag_tickTime;
