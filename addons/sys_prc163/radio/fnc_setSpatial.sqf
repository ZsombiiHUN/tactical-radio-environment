#include "..\script_component.hpp"
/*
 * Author: TRE contributors
 * Data event setSpatial: headset ear of the channel (M1/M2) in focus. Runs on every machine.
 *
 * Arguments:
 * 0: Radio ID <STRING>
 * 1: Event <STRING>
 * 2: Event data <ANY>
 * 3: Radio data <HASH>
 *
 * Return Value:
 * None
 *
 * Example:
 * ["ACRE_PRC163_ID_1", "setSpatial", -1] call tre_sys_data_fnc_dataEvent
 *
 * Public: No
 */

params ["", "", "_eventData", "_radioData"];

private _receivers = HASH_GET(_radioData,"receivers");
(_receivers select HASH_GET(_radioData,"focus")) set [RX_EAR, (-1 max round _eventData) min 1];
