#include "..\script_component.hpp"
/*
 * Author: TRE contributors
 * Data event getSpatial: headset ear of the channel (M1/M2) in focus, or of the channel being transmitted on
 * while this machine keys the radio (the voice monitor follows it).
 *
 * Arguments:
 * 0: Radio ID <STRING>
 * 1: Event <STRING>
 * 2: Event data <ANY>
 * 3: Radio data <HASH>
 *
 * Return Value:
 * -1 left, 0 both, 1 right <NUMBER>
 *
 * Example:
 * ["ACRE_PRC163_ID_1", "getSpatial"] call tre_sys_data_fnc_dataEvent
 *
 * Public: No
 */

params ["_radioId", "", "", "_radioData"];

private _receivers = HASH_GET(_radioData,"receivers");
if (isNil "_receivers") exitWith {0};
private _index = HASH_GET(_radioData,"focus");
if (SCRATCH_GET_DEF(_radioId,"PTTDown",false)) then {
    _index = SCRATCH_GET_DEF(_radioId,"txReceiver",_index);
};
(_receivers select _index) select RX_EAR
