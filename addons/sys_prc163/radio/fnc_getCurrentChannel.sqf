#include "..\script_component.hpp"
/*
 * Author: TRE contributors
 * Data event getCurrentChannel: preset (zero-based) of the channel (M1/M2) in focus on the panel.
 *
 * Arguments:
 * 0: Radio ID <STRING>
 * 1: Event <STRING>
 * 2: Event data <ANY>
 * 3: Radio data <HASH>
 *
 * Return Value:
 * Preset <NUMBER>
 *
 * Example:
 * ["ACRE_PRC163_ID_1", "getCurrentChannel"] call tre_sys_data_fnc_dataEvent
 *
 * Public: No
 */

params ["", "", "", "_radioData"];

private _receivers = HASH_GET(_radioData,"receivers");
if (isNil "_receivers") exitWith {0};
(_receivers select HASH_GET(_radioData,"focus")) select RX_CHANNEL
