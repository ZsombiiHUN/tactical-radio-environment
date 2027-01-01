#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Picks up a ground spike antenna and saves it in the inventory.
 *
 * Arguments:
 * 0: Unit <OBJECT>
 * 1: Ground Spike Antenna <OBJECT>
 *
 * Return Value:
 * None
 *
 * Example:
 * [acre_player, cursorTarget] call tre_sys_gsa_fnc_pickUp
 *
 * Public: No
 */

params ["_unit", "_gsa"];

private _item = [_gsa] call FUNC(getGsaItem);
if (_item == "") exitWith {};

if !(_unit canAdd _item) exitWith {
    [[ICON_RADIO_CALL], [localize LSTRING(inventoryFull)]] call CBA_fnc_notify;
};

if (stance _unit == "STAND") then {
    [_unit, "AmovPercMstpSrasWrflDnon_diary"] call ace_common_fnc_doAnimation;
};

[{
    params ["_unit"];

    if (!alive _unit) exitWith {};

    // The server decides, so two players picking up the same antenna get one item
    [QGVAR(pickUpGsa), _this] call CBA_fnc_serverEvent;
}, [_unit, _gsa], 1] call CBA_fnc_waitAndExecute;
