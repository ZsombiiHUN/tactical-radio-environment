#include "script_component.hpp"
/*
 * Author: TRE
 * Returns an object and every container inside it, at any depth, for the radio ID search. A unit's own uniform,
 * vest and backpack are not in the list (their cargo is read with getGear), but containers stored inside them are,
 * e.g. a vest packed in the backpack. everyContainer only goes one level deep, so a radio in a vest in a backpack
 * in a crate used to be invisible to the server, which then garbage collected it and handed its ID out again.
 *
 * Arguments:
 * 0: Object <OBJECT>
 *
 * Return Value:
 * The object followed by all containers in it <ARRAY>
 *
 * Example:
 * [cursorObject] call tre_sys_server_fnc_getSearchObjects
 *
 * Public: No
 */

params ["_object"];

private _objects = [_object];
private _level = [_object];
if (_object isKindOf "Man") then {
    _level = [uniformContainer _object, vestContainer _object, backpackContainer _object] select {!isNull _x};
};

// Containers cannot be nested endlessly, but stop after a few levels anyway
for "_depth" from 1 to 4 do {
    if (_level isEqualTo []) then { break };
    private _next = [];
    {
        _next append ((everyContainer _x) apply {_x select 1});
    } forEach _level;
    _objects append _next;
    _level = _next;
};

_objects
