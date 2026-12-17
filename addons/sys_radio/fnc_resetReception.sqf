#include "script_component.hpp"
/*
 * Author: TRE contributors
 * Resets the reception state of a radio (fnc_updateReception) without playing a sound: closes the squelch and
 * lets the next transmission play its start sound. Also drops the radio's cached transmission list, so the next
 * handleMultipleTransmissions call checks the squelch again.
 *
 * Arguments:
 * 0: Receiving radio ID <STRING>
 * 1: Also forget the current transmissions <BOOL> (default: true)
 *
 * Return Value:
 * None
 *
 * Example:
 * ["ACRE_PRC343_ID_1"] call tre_sys_radio_fnc_resetReception
 *
 * Public: No
 */

params ["_radioId", ["_clearTransmissions", true]];

SCRATCH_SET(_radioId,"rxSquelchOpen",false);
SCRATCH_SET(_radioId,"rxSquelchBelowSince",-1);
SCRATCH_SET(_radioId,"rxStarted",false);
SCRATCH_SET(_radioId,"rxHeard",[]);
SCRATCH_SET(_radioId,"currentTransmissionRadioCache",[]);
if (_clearTransmissions) then {
    SCRATCH_SET(_radioId,"currentTransmissions",[]);
};
