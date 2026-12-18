#include "script_component.hpp"
/*
 * Author: TRE contributors
 * Channel data of every receiver of a radio, for matching transmissions (sys_modes availability functions).
 * A radio with one receiver has its current channel; a radio with several receivers (fnc_receiverCount) answers
 * its getReceiveChannelData data event, where a receiver that cannot receive (switched off, out of its band)
 * has no entry.
 *
 * Arguments:
 * 0: Radio ID <STRING>
 *
 * Return Value:
 * Channel data (HASH) per receiver <ARRAY>
 *
 * Example:
 * ["ACRE_PRC163_ID_1"] call tre_sys_radio_fnc_getReceiveChannelData
 *
 * Public: No
 */

params ["_radioId"];

if (([_radioId] call FUNC(receiverCount)) > 1) then {
    private _channels = [_radioId, "getReceiveChannelData"] call EFUNC(sys_data,dataEvent);
    if (isNil "_channels") then {[]} else {_channels select {_x isNotEqualTo []}}
} else {
    [[_radioId, "getCurrentChannelData"] call EFUNC(sys_data,dataEvent)]
};
