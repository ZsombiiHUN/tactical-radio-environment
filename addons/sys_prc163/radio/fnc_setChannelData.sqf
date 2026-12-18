#include "..\script_component.hpp"
/*
 * Author: TRE contributors
 * Data event setChannelData: the channel data is stored by the system handler (tre_sys_data_fnc_handleSetChannel).
 *
 * Arguments:
 * 0: Radio ID <STRING>
 * 1: Event <STRING>
 * 2: Event data <ANY>
 * 3: Radio data <HASH>
 *
 * Return Value:
 * None
 *
 * Example:
 * ["ACRE_PRC163_ID_1", "setChannelData", [0, _data]] call tre_sys_data_fnc_dataEvent
 *
 * Public: No
 */

TRACE_1("",_this);
