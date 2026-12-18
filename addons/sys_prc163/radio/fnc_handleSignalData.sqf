#include "..\script_component.hpp"
/*
 * Author: TRE contributors
 * Transmission event handleSignalData: the signal of a transmission, unchanged.
 *
 * Arguments:
 * 0: Radio ID <STRING>
 * 1: Event <STRING>
 * 2: [transmitting radio ID, receiving radio ID, signal 0..1, dBm, signal model] <ARRAY>
 * 3: Radio data <HASH>
 *
 * Return Value:
 * Signal data <ARRAY>
 *
 * Example:
 * ["ACRE_PRC163_ID_1", "handleSignalData", _signal] call tre_sys_data_fnc_transEvent
 *
 * Public: No
 */

_this select 2
