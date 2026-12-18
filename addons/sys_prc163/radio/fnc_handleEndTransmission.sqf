#include "..\script_component.hpp"
/*
 * Author: TRE contributors
 * Transmission event handleEndTransmission: a transmission the radio could hear stopped. Ends the reception on the
 * channel (M1/M2) that had it (end of receive sound), whatever it is tuned to now.
 *
 * Arguments:
 * 0: Radio ID <STRING>
 * 1: Event <STRING>
 * 2: [transmitting radio ID] <ARRAY>
 * 3: Radio data <HASH>
 *
 * Return Value:
 * True <BOOL>
 *
 * Example:
 * ["ACRE_PRC163_ID_1", "handleEndTransmission", ["ACRE_PRC152_ID_3"]] call tre_sys_data_fnc_transEvent
 *
 * Public: No
 */

params ["_radioId", "", "_eventData"];
_eventData params ["_txId"];

for "_i" from 0 to RECEIVER_COUNT - 1 do {
    private _key = RECEIVER_KEY(_radioId,_i);
    if (_txId in SCRATCH_GET_DEF(_key,"currentTransmissions",[]) || {_txId in SCRATCH_GET_DEF(_key,"rxHeard",[])}) then {
        if ([_radioId, _txId, _key] call EFUNC(sys_radio,endReception)) then {
            SCRATCH_SET(_key,"receivingSignal",0);
        };
    };
};

true
