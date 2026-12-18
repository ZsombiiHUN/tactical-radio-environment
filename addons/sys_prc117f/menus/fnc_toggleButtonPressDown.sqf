#include "..\script_component.hpp"
/*
 * Author: ACRE2Team
 * Show the pressed key for 150 ms.
 *
 * Arguments:
 * 0: Key name <STRING>
 * 1: Clicked key <CONTROL>
 *
 * Return Value:
 * None
 *
 * Example:
 * ["ENT", _key] call tre_sys_prc117f_fnc_toggleButtonPressDown
 *
 * Public: No
 */

params ["_button", "_key"];
private _overlay = (ctrlParent _key) displayCtrl 1000;
private _sequence = (_overlay getVariable ["sequence", 0]) + 1;
_overlay setVariable ["sequence", _sequence];
_overlay ctrlSetPosition (ctrlPosition _key);
_overlay ctrlSetText format ["\z\tre\addons\sys_prc117f\Data\panel\%1.paa", toLower _button];
_overlay ctrlSetTextColor [0.72, 0.72, 0.72, 1];
_overlay ctrlCommit 0;

// Visual feedback must clear even while the radio is powered off.
[FUNC(toggleButtonPressUp), [_overlay, _sequence], 0.15] call CBA_fnc_waitAndExecute;
