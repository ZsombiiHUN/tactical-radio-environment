#include "script_component.hpp"
/*
 * Author: TRE contributors
 * A radio channel as one piece of text for the radio report. Leaves out the encryption key.
 *
 * Arguments:
 * 0: Channel from fnc_readChannel <ARRAY>
 * 1: Transmit side (true) or receive side (false) <BOOL>
 *
 * Return Value:
 * Text <STRING>
 *
 * Example:
 * [_channel, true] call tre_sys_report_fnc_channelText
 *
 * Public: No
 */

params ["_channel", "_transmit"];

if (_channel isEqualTo []) exitWith { "" };

private _frequency = _channel select CHANNEL_FREQUENCY;
private _modulation = _channel select CHANNEL_MODULATION;
private _parts = [
    ["RX", "TX"] select _transmit,
    if (_frequency < 0) then { "?" } else { _frequency toFixed 5 },
    [_modulation, "-"] select (_modulation == NO_VALUE),
    ["plain", "encrypted"] select (_channel select CHANNEL_ENCRYPTED),
    format ["tone %1", (_channel select CHANNEL_TONE) max 0]
];
if (_transmit) then {
    _parts pushBack format ["%1mW", _channel select CHANNEL_POWER];
};
_parts joinString " "
