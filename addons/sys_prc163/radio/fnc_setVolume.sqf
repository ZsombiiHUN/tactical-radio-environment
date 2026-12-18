#include "..\script_component.hpp"
/*
 * Author: TRE contributors
 * Data event setVolume: volume knob (0..1) of the channel (M1/M2) in focus. Runs on every machine.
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
 * ["ACRE_PRC163_ID_1", "setVolume", 0.6] call tre_sys_data_fnc_dataEvent
 *
 * Public: No
 */

params ["", "", "_eventData", "_radioData"];

private _receivers = HASH_GET(_radioData,"receivers");
(_receivers select HASH_GET(_radioData,"focus")) set [RX_VOLUME, (0 max _eventData) min 1];
