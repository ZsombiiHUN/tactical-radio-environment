#include "..\script_component.hpp"
/*
 * Author: TRE contributors
 * Data event setCurrentChannel: tunes the channel (M1/M2) in focus to a preset. Runs on every machine (synchronised
 * setter). Tuning off the preset of the selector turns the selector to FP (keypad tuning), like the panel.
 *
 * Arguments:
 * 0: Radio ID <STRING>
 * 1: Event <STRING>
 * 2: Event data <ANY>
 * 3: Radio data <HASH>
 *
 * Return Value:
 * None
 *
 * Example:
 * ["ACRE_PRC163_ID_1", "setCurrentChannel", 4] call tre_sys_data_fnc_dataEvent
 *
 * Public: No
 */

params ["", "", "_eventData", "_radioData"];

private _receivers = HASH_GET(_radioData,"receivers");
private _preset = (0 max floor _eventData) min (count HASH_GET(_radioData,"channels") - 1);
private _receiver = _receivers select HASH_GET(_radioData,"focus");
_receiver set [RX_CHANNEL, _preset];
if ((_receiver select RX_SELECTOR) != _preset + 1) then {
    _receiver set [RX_SELECTOR, 0];
};
if ((_receiver select RX_SELECTOR) == 0) then {
    _receiver set [RX_FP, _preset];
};
// Explicit nil: ending on an if-then with no value broke the caller (see fnc_setChannelData)
nil
