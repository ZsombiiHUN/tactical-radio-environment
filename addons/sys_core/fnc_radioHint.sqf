#include "script_component.hpp"
/*
 * Author: TRE
 * Shows a radio notification when radio reminders are on. The same text is shown at most once every 6 seconds.
 *
 * Arguments:
 * 0: Text <STRING>
 *
 * Return Value:
 * None
 *
 * Example:
 * ["Radio is off"] call tre_sys_core_fnc_radioHint
 *
 * Public: No
 */
// Only report a local action or transition. Repeated PTT attempts share the cooldown.
params ["_text"];
if (!GVAR(radioHints) || {_text == ""}) exitWith {};
if (_text == (missionNamespace getVariable [QGVAR(lastRadioHint), ""]) && {
    diag_tickTime < GVAR(nextRadioHint)
}) exitWith {};
GVAR(lastRadioHint) = _text;
GVAR(nextRadioHint) = diag_tickTime + 6;
[[ICON_RADIO_CALL], [_text], true] call CBA_fnc_notify;
