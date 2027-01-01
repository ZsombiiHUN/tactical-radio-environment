#include "script_component.hpp"
/*
 * Author: TRE Team
 * The ID a received transmission came in with (fnc_encodeRadioId), to start its reception again. Without it, a
 * transmission on another channel than the focused one of a multi-channel radio would move to the focused one.
 *
 * Arguments:
 * 0: Radio ID of the transmitting radio <STRING>
 *
 * Return Value:
 * Radio ID, with the channel it transmits on for a multi-channel radio <STRING>
 *
 * Example:
 * ["ACRE_PRC163_ID_1"] call tre_sys_core_fnc_encodeReceivedRadioId
 *
 * Public: No
 */

params ["_radioId"];

private _channel = SCRATCH_GET_DEF(_radioId,"remoteTxChannel",-1);
if (_channel < 0) exitWith {_radioId};
format ["%1~%2", _radioId, _channel]
