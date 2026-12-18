#include "..\script_component.hpp"
/*
 * Author: TRE contributors
 * Interact event closeGui: the AN/PRC-163 panel closed.
 *
 * Arguments:
 * 0: Radio ID <STRING>
 *
 * Return Value:
 * True <BOOL>
 *
 * Example:
 * ["ACRE_PRC163_ID_1"] call tre_sys_prc163_fnc_closeGui
 *
 * Public: No
 */

params ["_radioId"];

[_radioId, false] call EFUNC(sys_radio,setRadioOpenState);
if (GVAR(renderPFH) >= 0) then {
    [GVAR(renderPFH)] call CBA_fnc_removePerFrameHandler;
    GVAR(renderPFH) = -1;
};
GVAR(currentRadioId) = "";
GVAR(entry) = "";

true
