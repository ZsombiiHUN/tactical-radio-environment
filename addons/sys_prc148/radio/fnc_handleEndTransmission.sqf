#include "..\script_component.hpp"
/*
 * Author: ACRE2Team
 * SHORT DESCRIPTION
 *
 * Arguments:
 * 0: ARGUMENT ONE <TYPE>
 * 1: ARGUMENT TWO <TYPE>
 *
 * Return Value:
 * RETURN VALUE <TYPE>
 *
 * Example:
 * [ARGUMENTS] call tre_sys_prc148_fnc_handleEndTransmission
 *
 * Public: No
 */

params ["_radioId", "", "_eventData"];

_eventData params ["_txId"];
[_radioId, _txId] call EFUNC(sys_radio,endReception);

true;
