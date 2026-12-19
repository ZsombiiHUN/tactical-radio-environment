#include "script_component.hpp"
/*
 * Author: TRE
 * Fired event handler (all vehicles and units): records the shot, and the explosion when the projectile goes off,
 * as loud events that mask voices for AI nearby (fnc_aiHearingNoise).
 *
 * Arguments:
 * 0: Unit or vehicle <OBJECT>
 * 1: Weapon <STRING>
 * 2: Muzzle <STRING>
 * 3: Mode <STRING>
 * 4: Ammo <STRING>
 * 5: Magazine <STRING>
 * 6: Projectile <OBJECT>
 *
 * Return Value:
 * None
 *
 * Example:
 * _this call tre_sys_core_fnc_aiHearingFired
 *
 * Public: No
 */

params ["_unit", "_weapon", "", "", "_ammo", "", "_projectile"];

if (GVAR(revealToAI) <= 0 || {isNull _unit}) exitWith {};

private _position = getPosASL _unit;
if (_position vectorDistance (getPosASL acre_player) > AI_HEARING_EVENT_RANGE) exitWith {};

([_ammo] call FUNC(aiHearingAmmoLevel)) params ["_shot", "_blast"];

// A thrown grenade has no muzzle report
if (_weapon != "Throw" && {_weapon != "Put"}) then {
    private _coef = 1;
    if (_unit isKindOf "CAManBase") then {
        private _muzzleItem = (_unit weaponAccessories _weapon) param [0, ""];
        if (_muzzleItem != "") then {
            _coef = GVAR(aiHearingSuppressors) get _muzzleItem;
            if (isNil "_coef") then {
                _coef = getNumber (configFile >> "CfgWeapons" >> _muzzleItem >> "ItemInfo" >> "AmmoCoef" >> "audibleFire");
                if (_coef <= 0) then {_coef = 1};
                GVAR(aiHearingSuppressors) set [_muzzleItem, _coef];
            };
        };
    };
    GVAR(aiHearingEvents) pushBack [_position, time, _shot + 10 * log _coef, AI_HEARING_SHOT_HOLD];
};

if (_blast > 0 && {!isNull _projectile}) then {
    _projectile addEventHandler ["Explode", {
        params ["_projectile", "_position"];
        ([typeOf _projectile] call FUNC(aiHearingAmmoLevel)) params ["", "_blast"];
        GVAR(aiHearingEvents) pushBack [_position, time, _blast, AI_HEARING_BLAST_HOLD];
    }];
};

private _excess = count GVAR(aiHearingEvents) - AI_HEARING_EVENT_MAX;
if (_excess > 0) then {
    GVAR(aiHearingEvents) deleteRange [0, _excess];
};
