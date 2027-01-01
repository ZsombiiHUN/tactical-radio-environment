#include "script_component.hpp"
/*
 * Author: TRE
 * Mouse on a knob of the RJ-1: left click one step forward, right click one back.
 *
 * Arguments:
 * 0: Knob, "switch" or "preset" <STRING>
 * 1: [mouse button, pressed] <ARRAY>
 *
 * Return Value:
 * None
 *
 * Example:
 * ["switch", [0, true]] call tre_sys_jamming_fnc_soldierTurn
 *
 * Public: No
 */

params ["_knob", "_mouse"];
_mouse params ["_button", "_pressed"];

if (!_pressed || {!(_button in [0, 1])}) exitWith {};
private _step = [1, -1] select _button;
private _old = [GVAR(soldierSwitch), GVAR(soldierPreset)];
if (_knob == "switch") then {
    GVAR(soldierSwitch) = ((GVAR(soldierSwitch) + _step) max SWITCH_OFF) min SWITCH_JAM;
    if (_old select 0 == SWITCH_OFF && {GVAR(soldierSwitch) != SWITCH_OFF}) then {
        GVAR(soldierLampTest) = diag_tickTime + LAMP_TEST;
    };
} else {
    GVAR(soldierPreset) = ((GVAR(soldierPreset) + _step) max 1) min SOLDIER_PRESETS;
};
if ([GVAR(soldierSwitch), GVAR(soldierPreset)] isEqualTo _old) exitWith {};

GVAR(soldierTries) = 0;
GVAR(soldierSendAt) = diag_tickTime + 0.4;
["Acre_GenericClick", [0, 0, 0], [0, 0, 0], 0.6, false] call EFUNC(sys_sounds,playSound);
