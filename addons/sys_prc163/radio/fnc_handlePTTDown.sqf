#include "..\script_component.hpp"
/*
 * Author: TRE contributors
 * Transmission event handlePTTDown: keys the radio on a channel (M1/M2), the one in focus or the one of the
 * "Multi-Channel Radio Transmit on Channel" key. Refused on a receive-only preset or a preset out of the channel's
 * band.
 *
 * Arguments:
 * 0: Radio ID <STRING>
 * 1: Event <STRING>
 * 2: [channel (zero-based)], or [] for the channel in focus <ARRAY>
 * 3: Radio data <HASH>
 *
 * Return Value:
 * Transmitting <BOOL>
 *
 * Example:
 * ["ACRE_PRC163_ID_1", "handlePTTDown", [1]] call tre_sys_data_fnc_transEvent
 *
 * Public: No
 */

params ["_radioId", "", ["_eventData", []], "_radioData"];

if !([_radioId] call EFUNC(sys_radio,canUnitTransmit)) exitWith {false};

private _receivers = HASH_GET(_radioData,"receivers");
private _index = HASH_GET(_radioData,"focus");
if (_eventData isEqualType [] && {_eventData isNotEqualTo []} && {(_eventData select 0) isEqualType 0}) then {
    _index = (0 max (_eventData select 0)) min (count _receivers - 1);
};
private _receiver = _receivers select _index;
private _channel = [_radioId, "getChannelData", _receiver select RX_CHANNEL, _radioData] call FUNC(getChannelData);
if (HASH_GET(_channel,"rxOnly")) exitWith {
    [localize ELSTRING(sys_core,receiveOnly)] call EFUNC(sys_core,radioHint);
    false
};
if !([_index, HASH_GET(_channel,"frequencyTX")] call EFUNC(sys_prc163,isInBand)) exitWith {
    [format [localize LSTRING(outOfBand), _index + 1]] call EFUNC(sys_core,radioHint);
    false
};

SCRATCH_SET(_radioId,"txReceiver",_index);
SCRATCH_SET(_radioId,"PTTDown",true);
[_radioId, "Acre_GenericBeep", [0, 0, 0], [0, 1, 0], (_receiver select RX_VOLUME) ^ 3, _receiver select RX_EAR] call EFUNC(sys_radio,playRadioSound);

true
