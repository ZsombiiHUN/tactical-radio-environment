#include "script_component.hpp"
/*
 * Author: TRE
 * Returns the class of the antenna mast packed in the backpack a unit wears.
 *
 * Arguments:
 * 0: Unit <OBJECT>
 *
 * Return Value:
 * Class name of the mast, "" if the backpack is not a packed mast <STRING>
 *
 * Example:
 * [acre_player] call tre_sys_gsa_fnc_getPackedMast
 *
 * Public: No
 */

params ["_unit"];

private _backpack = backpack _unit;
if (_backpack == "") exitWith { "" };

getText (configFile >> "CfgVehicles" >> _backpack >> QGVAR(mast))
