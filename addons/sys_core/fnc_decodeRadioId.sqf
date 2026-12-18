#include "script_component.hpp"
/*
 * Author: TRE contributors
 * Splits the radio ID of a voice start message. A radio with several receivers (tre_sys_radio_fnc_receiverCount)
 * sends "<radio ID>~<transmit channel>" (fnc_handleMultiPttKeyPress), so other players know which of its channels
 * is transmitting without waiting for its synchronised state. Anything else is a plain radio ID.
 *
 * Arguments:
 * 0: Radio ID from the message <STRING>
 *
 * Return Value:
 * [radio ID, zero-based transmit channel or -1] <ARRAY>
 *
 * Example:
 * ["ACRE_PRC163_ID_1~4"] call tre_sys_core_fnc_decodeRadioId
 *
 * Public: No
 */

params ["_wire"];

private _parts = _wire splitString "~";
if (count _parts != 2) exitWith {[_wire, -1]};
_parts params ["_radioId", "_value"];
private _channel = parseNumber _value;
// Only a whole, non-negative channel of a known multi-receiver radio
if (_channel < 0 || {str (floor _channel) != _value} || {([_radioId] call EFUNC(sys_radio,receiverCount)) < 2}) exitWith {
    [_wire, -1]
};
[_radioId, _channel]
