#include "..\script_component.hpp"
/*
 * Author: TRE contributors
 * Data event getState: a value of the radio's data (channels, receivers, focus, radioOn, audioPath, ...).
 *
 * Arguments:
 * 0: Radio ID <STRING>
 * 1: Event <STRING>
 * 2: Event data <ANY>
 * 3: Radio data <HASH>
 *
 * Return Value:
 * Value <ANY>
 *
 * Example:
 * ["ACRE_PRC163_ID_1", "getState", "focus"] call tre_sys_data_fnc_dataEvent
 *
 * Public: No
 */

params ["", "", "_eventData", "_radioData"];

HASH_GET(_radioData,_eventData)
