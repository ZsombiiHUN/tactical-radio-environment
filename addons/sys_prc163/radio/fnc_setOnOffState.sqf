#include "..\script_component.hpp"
/*
 * Author: TRE contributors
 * Data event setOnOffState. Runs on every machine.
 *
 * Arguments:
 * 0: Radio ID <STRING>
 * 1: Event <STRING>
 * 2: Event data <ANY>
 * 3: Radio data <HASH>
 *
 * Return Value:
 * Handled <BOOL>
 *
 * Example:
 * ["ACRE_PRC163_ID_1", "setOnOffState", 1] call tre_sys_data_fnc_dataEvent
 *
 * Public: No
 */

params ["_radioId", "", "_eventData", "_radioData"];

HASH_SET(_radioData,"radioOn",_eventData);

// ZERO survives power off, like the real radio: only entering a key in PGM clears it
if (_eventData == 0 && {_radioId == GVAR(currentRadioId)}) then {
    [] call FUNC(resetPanel);
};

// Return a value: ending on the if-then above broke processRadioEvent (GIAS pre stack size violation on power off)
true
