#include "..\script_component.hpp"
/*
 * Author: TRE contributors
 * Transmission event handlePTTUp: unkeys the radio.
 *
 * Arguments:
 * 0: Radio ID <STRING>
 * 1: Event <STRING>
 * 2: Event data <ANY>
 * 3: Radio data <HASH>
 *
 * Return Value:
 * True <BOOL>
 *
 * Example:
 * ["ACRE_PRC163_ID_1", "handlePTTUp"] call tre_sys_data_fnc_transEvent
 *
 * Public: No
 */

params ["_radioId", "", "", "_radioData"];

private _receivers = HASH_GET(_radioData,"receivers");
private _focus = HASH_GET(_radioData,"focus");
private _index = SCRATCH_GET_DEF(_radioId,"txReceiver",_focus);
if (_index < 0) then {_index = _focus};
private _receiver = _receivers select ((0 max _index) min (count _receivers - 1));
SCRATCH_SET(_radioId,"PTTDown",false);
SCRATCH_SET(_radioId,"txReceiver",-1);
[_radioId, "Acre_GenericClickOff", [0, 0, 0], [0, 1, 0], (_receiver select RX_VOLUME) ^ 3, _receiver select RX_EAR] call EFUNC(sys_radio,playRadioSound);

true
