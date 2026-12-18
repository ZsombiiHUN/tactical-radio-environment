#include "script_component.hpp"
/*
 * Author: TRE contributors
 * Radio ID for the voice start message of a radio being keyed: a radio with several receivers adds the channel
 * it transmits on ("<radio ID>~<channel>", see fnc_decodeRadioId). Other radios send their plain ID.
 *
 * Arguments:
 * 0: Radio ID <STRING>
 *
 * Return Value:
 * Radio ID for the message <STRING>
 *
 * Example:
 * ["ACRE_PRC163_ID_1"] call tre_sys_core_fnc_encodeRadioId
 *
 * Public: No
 */

params ["_radioId"];

if (([_radioId] call EFUNC(sys_radio,receiverCount)) < 2) exitWith {_radioId};
private _channel = [_radioId, "getTransmitChannel"] call EFUNC(sys_data,dataEvent);
if (isNil "_channel" || {!(_channel isEqualType 0)} || {_channel < 0}) exitWith {_radioId};
format ["%1~%2", _radioId, floor _channel]
