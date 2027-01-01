#include "script_component.hpp"
/*
 * Author: TRE
 * A simulated handheld antenna pattern: a broad peak to the front, 20 dB less at the sides, 40 dB less to the rear.
 *
 * Arguments:
 * 0: Level straight ahead (dBm) <NUMBER>
 * 1: Angle away from it (degrees) <NUMBER>
 *
 * Return Value:
 * Level (dBm) <NUMBER>
 *
 * Example:
 * [-70, 90] call tre_sys_beacon_fnc_directionalLevel
 *
 * Public: No
 */

params ["_level", "_offset"];
_level - 20 * (1 - cos _offset)
