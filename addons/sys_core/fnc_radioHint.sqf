#include "script_component.hpp"
// Only report a local action or transition. Repeated PTT attempts share the cooldown.
params ["_text"];
if (!GVAR(radioHints) || {_text == ""}) exitWith {};
if (_text == (missionNamespace getVariable [QGVAR(lastRadioHint), ""]) && {
    diag_tickTime < GVAR(nextRadioHint)
}) exitWith {};
GVAR(lastRadioHint) = _text;
GVAR(nextRadioHint) = diag_tickTime + 6;
[[ICON_RADIO_CALL], [_text], true] call CBA_fnc_notify;
