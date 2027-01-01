#include "script_component.hpp"
/*
 * Author: TRE
 * Band of a preset of the RJ-1, from the mission maker's setting ("30-88").
 *
 * Arguments:
 * 0: Preset, 1 to 5 <NUMBER>
 *
 * Return Value:
 * [lowest, highest] (MHz), [] when the setting is not a band between 30 and 512 MHz <ARRAY>
 *
 * Example:
 * [1] call tre_sys_jamming_fnc_soldierBand
 *
 * Public: No
 */

params ["_preset"];

private _parts = (missionNamespace getVariable [format ["%1%2", QGVAR(soldierPreset), _preset], ""]) splitString " -";
if (count _parts != 2 || {_parts findIf {(_x splitString "0123456789.") isNotEqualTo []} >= 0}) exitWith { [] };
(_parts apply { parseNumber _x }) params ["_low", "_high"];
if (_low >= _high || {_low < SOLDIER_LOWEST} || {_high > SOLDIER_HIGHEST}) exitWith { [] };

[_low, _high]
