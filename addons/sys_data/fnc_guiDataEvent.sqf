#include "script_component.hpp"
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
 * [ARGUMENTS] call tre_sys_data_fnc_guiDataEvent
 *
 * Public: No
 */

private _params = ["CfgAcreDataInterface", EGVAR(sys_radio,currentRadioDialog)];
//_params pushBack tre_sys_radio_currentRadioDialog;
_params append _this;
if ((_this select 0) in ["setVolume", "setSpatial"]) then {
    [_params select 1, _this select 0, _this select 1] call EFUNC(sys_radio,rememberAudio);
};
if ((_this select 0) == "setCurrentChannel") exitWith {
    _params call FUNC(acreEvent);
    [_params select 1] call EFUNC(sys_radio,rememberChannel);
};
_params call FUNC(acreEvent);
