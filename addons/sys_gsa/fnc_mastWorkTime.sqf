#include "script_component.hpp"
/*
 * Author: TRE
 * Time to set up or pack an antenna mast. Someone of the same side next to the unit helps.
 *
 * Arguments:
 * 0: Unit <OBJECT>
 *
 * Return Value:
 * Time in seconds <NUMBER>
 *
 * Example:
 * [acre_player] call tre_sys_gsa_fnc_mastWorkTime
 *
 * Public: No
 */

params ["_unit"];

private _helper = (_unit nearEntities ["CAManBase", MAST_HELPER_DISTANCE]) findIf {
    _x != _unit
    && {alive _x}
    && {side group _x == side group _unit}
    && {lifeState _x != "INCAPACITATED"}
    && {!(_x getVariable ["ACE_isUnconscious", false])}
};

GVAR(mastSetupTime) * ([1, MAST_HELPER_FACTOR] select (_helper != -1))
