#include "..\script_component.hpp"
/*
 * Author: TRE contributors
 * Data event getVolume: volume of the channel (M1/M2) in focus after the volume curve.
 *
 * Arguments:
 * 0: Radio ID <STRING>
 * 1: Event <STRING>
 * 2: Event data <ANY>
 * 3: Radio data <HASH>
 *
 * Return Value:
 * Volume 0..1 <NUMBER>
 *
 * Example:
 * ["ACRE_PRC163_ID_1", "getVolume"] call tre_sys_data_fnc_dataEvent
 *
 * Public: No
 */

params ["", "", "", "_radioData"];

private _receivers = HASH_GET(_radioData,"receivers");
if (isNil "_receivers") exitWith {1};
((_receivers select HASH_GET(_radioData,"focus")) select RX_VOLUME) ^ 3
