#include "script_component.hpp"
/*
 * Author: TRE
 * Masking levels of an ammo type at 1 m: the muzzle report (scaled by the ammo's audibleFire, rifle = 35) and the
 * explosion (scaled by indirectHitRange, -1 if the ammo doesn't explode). Cached per ammo class.
 *
 * Arguments:
 * 0: Ammo class <STRING>
 *
 * Return Value:
 * [Shot level (dBA), Blast level (dBA) or -1] <ARRAY>
 *
 * Example:
 * ["B_65x39_Caseless"] call tre_sys_core_fnc_aiHearingAmmoLevel
 *
 * Public: No
 */

params [["_ammo", "", [""]]];

private _cached = GVAR(aiHearingAmmoLevels) get _ammo;
if (!isNil "_cached") exitWith {_cached};

private _config = configFile >> "CfgAmmo" >> _ammo;
private _audible = getNumber (_config >> "audibleFire") max 0.01;
private _shot = AI_HEARING_SHOT_LEVEL + ((10 * log (_audible / 35)) max -30 min 10);

private _blast = -1;
if (getNumber (_config >> "explosive") > 0.5 && {getNumber (_config >> "indirectHit") > 0}) then {
    private _range = getNumber (_config >> "indirectHitRange") max 1;
    _blast = AI_HEARING_BLAST_LEVEL + ((10 * log (_range / 4)) max -10 min 10);
};

private _levels = [_shot, _blast];
GVAR(aiHearingAmmoLevels) set [_ammo, _levels];

_levels
