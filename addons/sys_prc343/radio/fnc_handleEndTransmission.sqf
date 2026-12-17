#include "..\script_component.hpp"
/*
 * Author: ACRE2Team
 * Function called when the radio transmission is ended. It manages the radio behaviour if there
 * are more than one transmission.
 *
 * Arguments:
 * 0: Radio ID <STRING>
 * 1: Event: "handleEndTransmission" <STRING> (Unused)
 * 2: Event data with transmitting ID <STRING>
 * 3: Radio data <HASH> (Unused)
 * 4: Remote <BOOL> (Unused)
 *
 * Return Value:
 * True <BOOL>
 *
 * Example:
 * ["ACRE_PRC343_ID_1", "handleEndTransmission", "ACRE_PRC343_ID_2", [], false] call tre_sys_prc343_fnc_handleEndTransmission
 *
 * Public: No
 */

params ["_radioId", "", "_eventData", "", ""];

_eventData params ["_txId"];
[_radioId, _txId] call EFUNC(sys_radio,endReception);

true;
