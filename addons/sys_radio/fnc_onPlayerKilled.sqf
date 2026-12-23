#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Handles death of unit, primarily for handling local player death.
 *
 * Arguments:
 * 0: Unit <OBJECT>
 *
 * Return Value:
 * Handled <BOOL>
 *
 * Example:
 * [player] call tre_sys_radio_fnc_onPlayerKilled
 *
 * Public: No
 */

TRACE_1("",_this);
params ["_unit"];

if (_unit == acre_player) then {
    LOG("acre_player died. resetting all radio info");
    {
        // Make sure the GUI state is closed so that other players can open the radio
        if ([_x, "getState", "radioGuiOpened"] call EFUNC(sys_data,dataEvent)) then {
            [_x, false] call FUNC(setRadioOpenState);
        };
    } forEach ([] call EFUNC(sys_data,getPlayerRadioList));

    [""] call FUNC(setActiveRadio);
};
