#include "..\script_component.hpp"
/*
 * Author: TRE contributors
 * Data event getOnOffState.
 *
 * Arguments:
 * 0: Radio ID <STRING>
 * 1: Event <STRING>
 * 2: Event data <ANY>
 * 3: Radio data <HASH>
 *
 * Return Value:
 * 1 on, 0 off <NUMBER>
 *
 * Example:
 * ["ACRE_PRC163_ID_1", "getOnOffState"] call tre_sys_data_fnc_dataEvent
 *
 * Public: No
 */

params ["", "", "", "_radioData"];

HASH_GET(_radioData,"radioOn")
