#include "script_component.hpp"
/*
 * Author: TRE
 * Returns whether an object is a tree, bush or other plant (sound goes through it almost freely).
 * Cached per model.
 *
 * Arguments:
 * 0: Object <OBJECT>
 *
 * Return Value:
 * Is foliage <BOOL>
 *
 * Example:
 * [cursorObject] call tre_sys_core_fnc_aiHearingIsFoliage
 *
 * Public: No
 */

params [["_object", objNull, [objNull]]];

if (isNull _object) exitWith {false};

private _model = toLowerANSI ((getModelInfo _object) select 1);
private _cached = GVAR(aiHearingFoliage) get _model;
if (!isNil "_cached") exitWith {_cached};

private _isFoliage = ["plants", "vegetation", "\tree\", "\bush\", "\trees\", "\bushes\"] findIf {_x in _model} != -1;
GVAR(aiHearingFoliage) set [_model, _isFoliage];

_isFoliage
