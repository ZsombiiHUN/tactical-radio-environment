#include "script_component.hpp"
/*
 * Author: TRE
 * Adds a jammer (see tre_api_fnc_addJammer).
 *
 * Arguments:
 * 0: Object the jammer is on: a vehicle, a unit carrying it, a radio tower or any object <OBJECT>
 * 1: Transmit power (W) <NUMBER> (default: 2000)
 * 2: Band [lowest, highest] (MHz) <ARRAY> (default: [30, 88])
 * 3: Sides it does not affect, or -1 for the side of the object's crew or carrier <ARRAY, NUMBER> (default: -1)
 * 4: Global: every machine (true), or only this one (false) <BOOL> (default: true)
 * 5: Antenna height above the top of the object (m), -1 for 1 m <NUMBER> (default: -1)
 * 6: On <BOOL> (default: true)
 *
 * Return Value:
 * Jammer ID, "" on bad arguments <STRING>
 *
 * Example:
 * [tower1, 2000, [30, 88], [west], true] call tre_sys_jamming_fnc_addJammer
 *
 * Public: No
 */

params [
    ["_object", objNull, [objNull]],
    ["_power", JAMMER_DEFAULT_POWER, [0]],
    ["_band", JAMMER_DEFAULT_BAND, [[]]],
    ["_sides", -1, [[], 0]],
    ["_global", true, [true]],
    ["_height", -1, [0]],
    ["_on", true, [true]]
];

if (isNull _object) exitWith {
    ERROR("addJammer: no object");
    ""
};
if (_power <= 0) exitWith {
    ERROR_1("addJammer: power must be above 0 W, got %1",_power);
    ""
};
if !(_band isEqualTypeArray [0, 0]) exitWith {
    ERROR_1("addJammer: band must be [lowest MHz, highest MHz], got %1",_band);
    ""
};
_band = [(_band select 0) min (_band select 1), (_band select 0) max (_band select 1)];

if (_sides isEqualType 0) then {
    // The owner's side: whoever is in it or carries it (an empty object has none)
    private _owner = [effectiveCommander _object, _object] select (_object isKindOf "CAManBase");
    _sides = [[], [side group _owner]] select (!isNull _owner && {alive _owner});
};
_sides = _sides select {_x isEqualType west};

GVAR(nextId) = GVAR(nextId) + 1;
// Unique across machines (clientOwner) and across rejoins of the same machine (random part)
private _id = format ["tre_jammer_%1_%2_%3", clientOwner, GVAR(nextId), floor random 1e6];
private _entry = [_object, _power, _band, _sides, _on, _height];

if (_global) then {
    [QGVAR(setJammer), [_id, _entry]] call CBA_fnc_serverEvent;
} else {
    GVAR(localJammers) set [_id, _entry];
    GVAR(version) = GVAR(version) + 1;
};
TRACE_3("jammer added",_id,_entry,_global);

_id
