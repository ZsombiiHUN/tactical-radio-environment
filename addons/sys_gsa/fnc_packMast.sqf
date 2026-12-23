#include "script_component.hpp"
/*
 * Author: TRE
 * Takes down an antenna mast and packs it in a backpack for the unit.
 *
 * Arguments:
 * 0: Unit, local <OBJECT>
 * 1: Mast <OBJECT>
 *
 * Return Value:
 * Started <BOOL>
 *
 * Example:
 * [acre_player, cursorObject] call tre_sys_gsa_fnc_packMast
 *
 * Public: No
 */

params ["_unit", "_mast"];

if (!alive _mast) exitWith { false };
if (backpack _unit != "") exitWith {
    [[ICON_RADIO_CALL], [localize LSTRING(backpackWorn)]] call CBA_fnc_notify;
    false
};

[
    _unit,
    localize LSTRING(packingMast),
    [_unit, _mast],
    {
        (_this select 0) params ["_unit", "_mast"];
        alive _unit
        && {alive _mast}
        && {isNull objectParent _unit}
        && {backpack _unit == ""}
        && {lifeState _unit != "INCAPACITATED"}
        && {!(_unit getVariable ["ACE_isUnconscious", false])}
        && {_unit distance _mast < MAST_REACH}
    },
    {
        // The server decides, so two players packing the same mast get one backpack
        [QGVAR(packMast), _this select 0] call CBA_fnc_serverEvent;
    }
] call FUNC(mastProgress);

true
