#include "script_component.hpp"
/*
 * Author: TRE
 * Returns how far a radio can be from an external antenna it is connected to.
 *
 * Arguments:
 * 0: Antenna, can be null <OBJECT>
 *
 * Return Value:
 * Distance in metres <NUMBER>
 *
 * Example:
 * [cursorObject] call tre_sys_gsa_fnc_getCableLength
 *
 * Public: No
 */

params ["_gsa"];

private _length = getNumber (configOf _gsa >> QGVAR(cableLength));
[ANTENNA_MAXDISTANCE, _length] select (_length > 0)
