#include "..\script_component.hpp"
/*
 * Author: TRE contributors
 * Time of the AN/PRC-163 display, from the mission clock (the radio takes it from GPS).
 * UTC is mission time minus the map's time zone, worked out from its longitude (15 degrees per hour).
 *
 * Arguments:
 * 0: UTC instead of local <BOOL>
 *
 * Return Value:
 * Time as HH:MM:SS <STRING>
 *
 * Example:
 * [true] call tre_sys_prc163_fnc_clock
 *
 * Public: No
 */

params ["_zulu"];

private _hours = dayTime;
if (_zulu) then {
    _hours = _hours - round (getNumber (configFile >> "CfgWorlds" >> worldName >> "longitude") / 15);
};
[(_hours mod 24 + 24) mod 24, "HH:MM:SS"] call BIS_fnc_timeToString
