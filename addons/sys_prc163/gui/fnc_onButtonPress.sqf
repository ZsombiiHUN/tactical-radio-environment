#include "..\script_component.hpp"
/*
 * Author: TRE contributors
 * A control of the AN/PRC-163 panel was clicked.
 * The panel is locked while the radio transmits.
 *
 * Arguments:
 * 0: Control <STRING>
 * 1: Mouse button (0 left, 1 right) <NUMBER> (default: 0)
 *
 * Return Value:
 * Handled <BOOL>
 *
 * Example:
 * ["PRE", 0] call tre_sys_prc163_fnc_onButtonPress
 *
 * Public: No
 */

params ["_key", ["_button", 0]];

private _radioId = GVAR(currentRadioId);
if (_radioId isEqualTo "" || {isNull PANEL_DISPLAY}) exitWith {false};
// The radio's own PTT state: ACRE_BROADCASTING_RADIOID stays set until TeamSpeak reports the end of speech, which may never come
if (SCRATCH_GET_DEF(_radioId,"PTTDown",false)) exitWith {false};

["Acre_GenericClick", [0, 0, 0], [0, 0, 0], 0.6, false] call EFUNC(sys_sounds,playSound);

[_radioId, _key, _button] call FUNC(panelKey);
[] call FUNC(render);
true
