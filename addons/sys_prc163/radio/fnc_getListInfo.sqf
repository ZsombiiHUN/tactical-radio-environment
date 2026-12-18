#include "..\script_component.hpp"
/*
 * Author: TRE contributors
 * Data event getListInfo: radio list and channel switch hints, as getChannelDescription.
 *
 * Arguments:
 * 0: Radio ID <STRING>
 * 1: Event <STRING>
 * 2: Event data <ANY>
 * 3: Radio data <HASH>
 *
 * Return Value:
 * Description <STRING>
 *
 * Example:
 * ["ACRE_PRC163_ID_1", "getListInfo"] call tre_sys_data_fnc_dataEvent
 *
 * Public: No
 */

_this call FUNC(getChannelDescription)
