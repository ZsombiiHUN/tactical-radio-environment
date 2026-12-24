#include "script_component.hpp"
/*
 * Author: TRE
 * Adds the actions of an antenna mast to the scroll menu, for players without the ACE interaction menu.
 *
 * Arguments:
 * 0: Mast <OBJECT>
 *
 * Return Value:
 * None
 *
 * Example:
 * [_mast] call tre_sys_gsa_fnc_addMastActions
 *
 * Public: No
 */

params ["_mast"];

_mast addAction [
    localize LSTRING(connect),
    {
        params ["_mast"];
        [_mast, ACRE_ACTIVE_RADIO] call FUNC(connect);
    },
    nil, 1.5, true, true, "",
    QUOTE(alive _target && {ACRE_ACTIVE_RADIO != ''} && {!([ARR_2(_this,_target)] call FUNC(isAntennaConnected))} && {[ARR_2(_target,ACRE_ACTIVE_RADIO)] call FUNC(isRadioCompatible)}),
    MAST_REACH
];
_mast addAction [
    localize LSTRING(disconnect),
    {
        params ["_mast", "_unit"];
        [_unit, _mast] call FUNC(disconnect);
    },
    nil, 1.5, true, true, "",
    QUOTE([ARR_2(_this,_target)] call FUNC(isAntennaConnected)),
    MAST_REACH
];
_mast addAction [
    localize LSTRING(packMast),
    {
        params ["_mast", "_unit"];
        [_unit, _mast] call FUNC(packMast);
    },
    nil, 1, false, true, "",
    "alive _target",
    MAST_REACH
];
