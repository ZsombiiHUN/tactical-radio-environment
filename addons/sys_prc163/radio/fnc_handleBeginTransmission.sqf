#include "..\script_component.hpp"
/*
 * Author: TRE contributors
 * Transmission event handleBeginTransmission: nothing to do, the panel shows reception from its own update.
 *
 * Arguments:
 * 0: Radio ID <STRING>
 * 1: Event <STRING>
 * 2: [transmitting radio ID] <ARRAY>
 * 3: Radio data <HASH>
 *
 * Return Value:
 * True <BOOL>
 *
 * Example:
 * ["ACRE_PRC163_ID_1", "handleBeginTransmission", ["ACRE_PRC152_ID_3"]] call tre_sys_data_fnc_transEvent
 *
 * Public: No
 */

true
