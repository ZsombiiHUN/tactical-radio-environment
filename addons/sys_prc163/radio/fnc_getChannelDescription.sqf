#include "..\script_component.hpp"
/*
 * Author: TRE contributors
 * Data event getChannelDescription: "M2 05 - FMLOSVOC05", the channel being transmitted on while keyed, otherwise
 * the channel (M1/M2) in focus. Shown in the transmit hint.
 *
 * Arguments:
 * 0: Radio ID <STRING>
 * 1: Event <STRING>
 * 2: Event data <ANY>
 * 3: Radio data <HASH>
 *
 * Return Value:
 * Description <STRING>
 *
 * Example:
 * ["ACRE_PRC163_ID_1", "getChannelDescription"] call tre_sys_data_fnc_dataEvent
 *
 * Public: No
 */

params ["_radioId", "", "", "_radioData"];

private _receivers = HASH_GET(_radioData,"receivers");
private _index = HASH_GET(_radioData,"focus");
if (SCRATCH_GET_DEF(_radioId,"PTTDown",false)) then {
    _index = SCRATCH_GET_DEF(_radioId,"txReceiver",_index);
};
private _preset = (_receivers select _index) select RX_CHANNEL;
private _channels = HASH_GET(_radioData,"channels");
private _channel = HASHLIST_SELECT(_channels,_preset);
format ["%1 %2 - %3", [localize LSTRING(m1), localize LSTRING(m2)] select _index, [_preset + 1, 2] call CBA_fnc_formatNumber, HASH_GET(_channel,"description")]
