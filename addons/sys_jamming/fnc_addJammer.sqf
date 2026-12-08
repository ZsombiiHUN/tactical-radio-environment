#include "script_component.hpp"
/*
 * Author: TRE
 * Adds a jammer (see tre_api_fnc_addJammer).
 *
 * Arguments:
 * 0: Object the jammer is on: a vehicle, a unit carrying it, a radio tower or any object <OBJECT>
 * 1: Transmit power (W), 1 to 100000 <NUMBER> (default: 2000)
 * 2: Band [lowest, highest] (MHz), within 1 to 10000 <ARRAY> (default: [30, 88])
 * 3: Sides it does not affect, or -1 for the side of whoever is in the object or carries it (followed when the object
 *    changes hands; when nobody is in it, the last side seen with it) <ARRAY, NUMBER> (default: -1)
 * 4: Global: every machine (true, sent to the server, see fnc_serverRequest), or only this one (false) <BOOL> (default: true)
 * 5: Antenna height above the top of the object (m), 0 to 200, -1 for 1 m <NUMBER> (default: -1)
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

if (_sides isEqualType 0 && {_sides != -1}) exitWith {
    ERROR_1("addJammer: sides must be an array of sides or -1 (the owner's side), got %1",_sides);
    ""
};
private _followOwner = _sides isEqualTo -1;
if (_followOwner) then {
    // Whoever is in it or carries it now (an empty object has none); fnc_getActiveJammers follows later changes
    _sides = [_object] call FUNC(ownerSides);
};

([[_object, _power, _band, _sides, _on, _height, _followOwner]] call FUNC(validateJammer)) params ["_error", "_entry"];
if (_error != "") exitWith {
    ERROR_1("addJammer: %1",_error);
    ""
};

GVAR(nextId) = GVAR(nextId) + 1;
// Unique across machines (clientOwner, which the server also checks) and across rejoins of the same machine (random
// part)
private _id = format ["tre_jammer_%1_%2_%3%4", clientOwner, GVAR(nextId), floor random 1e6, floor random 1e6];

if (_global) then {
    if (isServer) then {
        if !(["add", _id, _entry] call FUNC(serverRequest)) then {
            _id = "";
        };
    } else {
        ["add", _id, _entry] remoteExecCall [QFUNC(serverRequest), SERVER_OWNER];
    };
} else {
    GVAR(localJammers) set [_id, _entry];
    GVAR(version) = GVAR(version) + 1;
};
TRACE_3("jammer added",_id,_entry,_global);

_id
