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
 * [ARGUMENTS] call tre_sys_sem52sl_fnc_handleEndTransmission
 *
 * Public: No
 */

/*
 *  This function is called when a radio transmission is closed.
 *  It handles the radios behavior depending of the remaining
 *  transmissions.
 *
 *  Type of Event:
 *      Transmission
 *  Event:
 *      handleEndTransmission
 *  Event raised by:
 *      - Remote Start Speaking Event
 *
 *  Parsed parameters:
 *      0:  Radio ID
 *      1:  Event (-> "handleBeginTransmission")
 *      2:  Eventdata
 *          2.0:    Radio ID of transmitting radio
 *      3:  Radiodata
 *      4:  Remote Call (-> false)
 *
 *  Returned parameters:
 *      true
*/

params ["_radioId", "", "_eventData"];

_eventData params ["_txId"];
[_radioId, _txId] call EFUNC(sys_radio,endReception);
SCRATCH_SET(_radioId,"cachedTransmissions",false);
true;
