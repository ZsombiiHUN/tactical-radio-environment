#include "script_component.hpp"
/*
 * Author: TRE
 * Every CLEANUP_INTERVAL s, on every machine: forgets local jammers whose object was deleted and cache entries of
 * radios nobody asked about for JAM_CACHE_FORGET s. On the server also global jammers whose object was deleted, and
 * request counts of past windows. A destroyed jammer stays (it is off while dead, see fnc_getActiveJammers), so a
 * mission can still remove it by ID.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * None
 *
 * Example:
 * [] call tre_sys_jamming_fnc_cleanup
 *
 * Public: No
 */

private _goneLocal = (keys GVAR(localJammers)) select {isNull ((GVAR(localJammers) get _x) select JAMMER_OBJECT)};
if (_goneLocal isNotEqualTo []) then {
    {
        GVAR(localJammers) deleteAt _x;
    } forEach _goneLocal;
    GVAR(version) = GVAR(version) + 1;
    TRACE_1("local jammers of deleted objects removed",_goneLocal);
};

private _forget = diag_tickTime - JAM_CACHE_FORGET;
{
    GVAR(jamCache) deleteAt _x;
} forEach ((keys GVAR(jamCache)) select {((GVAR(jamCache) get _x) select 2) < _forget});
if (!isNil QGVAR(radioClasses)) then {
    {
        GVAR(radioClasses) deleteAt _x;
    } forEach ((keys GVAR(radioClasses)) select {((GVAR(radioClasses) get _x) select 0) < _forget});
};

{
    GVAR(lastOwnerSides) deleteAt _x;
} forEach ((keys GVAR(lastOwnerSides)) select {!(_x in GVAR(localJammers)) && {!(_x in GVAR(globalJammers))}});

if (!isServer) exitWith {};

{
    GVAR(requests) deleteAt _x;
} forEach ((keys GVAR(requests)) select {diag_tickTime - ((GVAR(requests) get _x) select 0) > REQUEST_WINDOW});

private _gone = (keys GVAR(globalJammers)) select {isNull ((GVAR(globalJammers) get _x) select JAMMER_OBJECT)};
if (_gone isEqualTo []) exitWith {};
{
    [_x, GVAR(globalJammers) get _x] call FUNC(serverForget);
    GVAR(globalJammers) deleteAt _x;
} forEach _gone;
publicVariable QGVAR(globalJammers);
GVAR(version) = GVAR(version) + 1;
TRACE_1("global jammers of deleted objects removed",_gone);
