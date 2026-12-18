#include "..\script_component.hpp"
/*
 * Author: ACRE2Team
 * Clear feedback unless another key was pressed.
 *
 * Arguments:
 * 0: Pressed key overlay <CONTROL>
 * 1: Press sequence number <NUMBER>
 *
 * Return Value:
 * None
 *
 * Example:
 * [_overlay, 1] call tre_sys_prc117f_fnc_toggleButtonPressUp
 *
 * Public: No
 */

params ["_overlay", "_sequence"];
if (isNull _overlay || {_sequence != (_overlay getVariable "sequence")}) exitWith {};
_overlay ctrlSetText "";
