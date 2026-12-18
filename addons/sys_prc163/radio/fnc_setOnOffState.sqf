#include "..\script_component.hpp"
/*
 * Author: TRE contributors
 * Data event setOnOffState. Runs on every machine.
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
 * ["ACRE_PRC163_ID_1", "setOnOffState", 1] call tre_sys_data_fnc_dataEvent
 *
 * Public: No
 */

params ["", "", "_eventData", "_radioData"];

HASH_SET(_radioData,"radioOn",_eventData);
