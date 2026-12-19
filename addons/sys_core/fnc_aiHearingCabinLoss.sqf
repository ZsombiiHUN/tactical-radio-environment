#include "script_component.hpp"
/*
 * Author: TRE
 * Returns how much a unit's vehicle cabin cuts sound going in or out (dB). 0 on foot or turned out.
 *
 * Arguments:
 * 0: Unit <OBJECT>
 *
 * Return Value:
 * Cabin loss (dB) <NUMBER>
 *
 * Example:
 * [player] call tre_sys_core_fnc_aiHearingCabinLoss
 *
 * Public: No
 */

params [["_unit", objNull, [objNull]]];

if (isNull _unit || {vehicle _unit isEqualTo _unit} || {isTurnedOut _unit}) exitWith {0};

private _attenuation = [_unit] call EFUNC(sys_attenuate,getVehicleAttenuation);

// Attenuation 0.5 is a fully closed cabin (same scale as fnc_getSurroundings)
AI_HEARING_CABIN_LOSS * ((_attenuation / 0.5) min 1 max 0)
