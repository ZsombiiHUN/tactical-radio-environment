#include "..\script_component.hpp"
/*
 * Author: TRE contributors
 * Interact event openGui: opens the AN/PRC-163 panel.
 *
 * Arguments:
 * 0: Radio ID <STRING>
 *
 * Return Value:
 * Opened <BOOL>
 *
 * Example:
 * ["ACRE_PRC163_ID_1"] call tre_sys_prc163_fnc_openGui
 *
 * Public: No
 */

params ["_radioId"];

// Externally used or not accessible radios cannot be opened
if !([_radioId] call EFUNC(sys_radio,canOpenRadio)) exitWith {false};

GVAR(currentRadioId) = _radioId;
GVAR(entry) = "";
GVAR(message) = "";
if !(createDialog QGVAR(Panel)) exitWith {
    GVAR(currentRadioId) = "";
    false
};

// Support reserved keybinds on the dialog (eg. Tab)
PANEL_DISPLAY call (uiNamespace getVariable "CBA_events_fnc_initDisplayCurator");
[_radioId, true] call EFUNC(sys_radio,setRadioOpenState);

[] call FUNC(render);
// Reception, transmission and the clock change without a button press
GVAR(renderPFH) = [{
    if (isNull PANEL_DISPLAY) exitWith {
        [_this select 1] call CBA_fnc_removePerFrameHandler;
        GVAR(renderPFH) = -1;
    };
    [] call FUNC(render);
}, 0.25] call CBA_fnc_addPerFrameHandler;

true
