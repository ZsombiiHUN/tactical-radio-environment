#include "..\script_component.hpp"
/*
 * Author: TRE contributors
 * Data event isExternalAudio: whether the radio plays through its loudspeaker.
 *
 * Arguments:
 * 0: Radio ID <STRING>
 * 1: Event <STRING>
 * 2: Event data <ANY>
 * 3: Radio data <HASH>
 *
 * Return Value:
 * Loudspeaker <BOOL>
 *
 * Example:
 * ["ACRE_PRC163_ID_1", "isExternalAudio"] call tre_sys_data_fnc_dataEvent
 *
 * Public: No
 */

params ["", "", "", "_radioData"];

HASH_GET(_radioData,"audioPath") == "INTAUDIO"
