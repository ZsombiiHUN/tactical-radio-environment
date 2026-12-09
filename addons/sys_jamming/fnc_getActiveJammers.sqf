#include "script_component.hpp"
/*
 * Author: TRE
 * Jammers that are on, local and global: switched on, object present and not destroyed. Built once per frame. The
 * sides a jammer spares are worked out here: for a jammer that follows its owner, the side of whoever is in its object
 * or carries it now (a captured jammer spares its captors), else the last side seen with it, else the side it was
 * added with.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * [[ID, entry (fnc_addJammer), sides it spares], ...] <ARRAY>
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
            private _sides = _entry select JAMMER_SIDES;
            if (_entry select JAMMER_FOLLOW_OWNER) then {
                private _now = [_object] call FUNC(ownerSides);
                if (_now isEqualTo []) then {
                    _sides = GVAR(lastOwnerSides) getOrDefault [_x, _sides];
                } else {
                    _sides = _now;
                    GVAR(lastOwnerSides) set [_x, _now];
                };
            };
            _active pushBack [_x, _entry, _sides];
        };
    } forEach (keys _jammers);
} forEach [GVAR(localJammers), GVAR(globalJammers)];

GVAR(active) = _active;
GVAR(activeFrame) = diag_frameNo;

_active
