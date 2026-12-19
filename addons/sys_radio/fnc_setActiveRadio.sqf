#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Updates the active radio.
 *
 * Arguments:
 * 0: Unique radio ID <STRING>
 *
 * Return Value:
 * Active radio updated <BOOL>
 *
 * Example:
 * ["ACRE_PRC343_ID_1"] call tre_sys_radio_fnc_setActiveRadio
 *
 * Public: No
 */

TRACE_1("SETTING ACTIVE RADIO",_this);

ACRE_ACTIVE_RADIO = _this select 0;
if (hasInterface && {([ACRE_ACTIVE_RADIO] call FUNC(getRadioBaseClassname)) == "ACRE_PRC163"}) then {
    [{!isNull findDisplay 46 && {time > 1} && {!dialog}}, {[] call EFUNC(sys_core,receiverTip)}] call CBA_fnc_waitUntilAndExecute;
};

true
