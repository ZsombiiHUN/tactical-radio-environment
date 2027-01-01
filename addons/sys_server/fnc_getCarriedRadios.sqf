#include "script_component.hpp"
/*
 * Author: TRE
 * Returns the TRE items in an object and in every container inside it, at any depth, for the radio ID search.
 * everyContainer only goes one level deep, so a radio in a vest in a backpack in a crate used to be invisible to the
 * server, which then garbage collected it and handed its ID out again.
 *
 * The server calls this for every unit, body, vehicle and crate, so most of the work is left to engine commands.
 *
 * Arguments:
 * 0: Object <OBJECT>
 *
 * Return Value:
 * Class name in lower case and the object or container it is in. What a unit wears counts as the unit itself <ARRAY>
 *
 * Example:
 * [cursorObject] call tre_sys_server_fnc_getCarriedRadios
 *
 * Public: No
 */

params ["_object"];

private _radios = [];
if (isNull _object) exitWith {_radios};

private _holders = [_object];
private _cargo = []; // Items of each holder
private _level = [];
if (_object isKindOf "Man") then {
    private _items = assignedItems _object;
    {
        if (!isNull _x) then {
            _items append (getItemCargo _x select 0);
            _level append everyContainer _x;
        };
    } forEach [uniformContainer _object, vestContainer _object, backpackContainer _object];
    _cargo pushBack _items;
} else {
    _cargo pushBack (getItemCargo _object select 0);
    _level = everyContainer _object;
};

// Containers cannot be nested endlessly, but stop after a few levels anyway
for "_depth" from 1 to 4 do {
    if (_level isEqualTo []) then { break };
    private _next = [];
    {
        private _container = _x select 1;
        _holders pushBack _container;
        _cargo pushBack (getItemCargo _container select 0);
        _next append everyContainer _container;
    } forEach _level;
    _level = _next;
};

// Most objects have no radio: one look at everything instead of one at each item
if ("acre" in toLower str _cargo) then {
    {
        private _holder = _holders select _forEachIndex;
        {
            if ((_x select [0, 4]) == "ACRE") then {
                _radios pushBack [toLower _x, _holder];
            };
        } forEach _x;
    } forEach _cargo;
};

_radios
