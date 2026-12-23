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
 * [ARGUMENTS] call tre_sys_prc117f_fnc_getChannelDataInternal
 *
 * Public: No
 */

TRACE_1("",_this);

params ["_radioId"];

private _channels = [_radioId, "getState", "channels"] call EFUNC(sys_data,dataEvent);

private _currentChannelId = -1;
if ((count _this) > 1) then {
    _currentChannelId = _this select 1;
} else {
    _currentChannelId = [_radioId, "getCurrentChannel"] call EFUNC(sys_data,dataEvent);
};

HASHLIST_SELECT(_channels,_currentChannelId)
