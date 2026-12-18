#include "..\script_component.hpp"
/*
 * Author: TRE contributors
 * Data event setState: [key, value]. Runs on every machine.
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
 * ["ACRE_PRC163_ID_1", "setState", ["focus", 1]] call tre_sys_data_fnc_dataEvent
 *
 * Public: No
 */

params ["", "", "_eventData", "_radioData"];

HASH_SET(_radioData,_eventData select 0,_eventData select 1);
