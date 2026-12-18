#include "..\script_component.hpp"
/*
 * Author: TRE contributors
 * Data event getTransmitChannel (multi-channel radios): the preset this machine transmits on, -1 when not keyed.
 *
 * Arguments:
 * 0: Radio ID <STRING>
 * 1: Event <STRING>
 * 2: Event data <ANY>
 * 3: Radio data <HASH>
 *
 * Return Value:
 * Preset (zero-based) or -1 <NUMBER>
 *
 * Example:
 * ["ACRE_PRC163_ID_1", "getTransmitChannel"] call tre_sys_data_fnc_dataEvent
 *
 * Public: No
 */

params ["_radioId", "", "", "_radioData"];

if !(SCRATCH_GET_DEF(_radioId,"PTTDown",false)) exitWith {-1};
private _index = SCRATCH_GET_DEF(_radioId,"txReceiver",-1);
if (_index < 0) exitWith {-1};
(HASH_GET(_radioData,"receivers") select _index) select RX_CHANNEL
