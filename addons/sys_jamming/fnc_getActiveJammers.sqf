#include "script_component.hpp"
/*
 * Author: TRE
 * Jammers that are on, local and global: switched on, object present and not destroyed. Built once per frame.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * [[ID, entry (fnc_addJammer)], ...] <ARRAY>
 *
 * Example:
 * [] call tre_sys_jamming_fnc_getActiveJammers
 *
 * Public: No
 */

if (!isNil QGVAR(activeFrame) && {GVAR(activeFrame) == diag_frameNo}) exitWith {
    GVAR(active)
};

private _active = [];
{
    private _jammers = _x;
    {
        private _entry = _jammers get _x;
        private _object = _entry select JAMMER_OBJECT;
        if ((_entry select JAMMER_ON) && {!isNull _object} && {alive _object || {_object isKindOf "Logic"}}) then {
            _active pushBack [_x, _entry];
        };
    } forEach (keys _jammers);
} forEach [GVAR(localJammers), GVAR(globalJammers)];

GVAR(active) = _active;
GVAR(activeFrame) = diag_frameNo;

_active
