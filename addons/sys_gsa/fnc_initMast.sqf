#include "script_component.hpp"
/*
 * Author: TRE
 * Drives the guy stakes of a new antenna mast into the ground where its ropes reach it, and removes them with the
 * mast. Runs everywhere for every mast, also ones placed in Eden, by Zeus or by a script.
 *
 * Arguments:
 * 0: Mast <OBJECT>
 *
 * Return Value:
 * None
 *
 * Example:
 * [_mast] call tre_sys_gsa_fnc_initMast
 *
 * Public: No
 */

params ["_mast"];

if (isServer) then {
    _mast addEventHandler ["Deleted", {
        params ["_mast"];
        { deleteVehicle _x } forEach (_mast getVariable [QGVAR(stakes), []]);
    }];
    // The ropes are gone with a destroyed mast. Runs everywhere, because the mast belongs to the player who set it up
    _mast addMPEventHandler ["MPKilled", {
        params ["_mast"];
        if (!isServer) exitWith {};
        { deleteVehicle _x } forEach (_mast getVariable [QGVAR(stakes), []]);
    }];
};

// Only the machine that created the mast knows for sure where it stands: elsewhere its position can arrive late
if (!local _mast) exitWith {};

// The mast gets its position after it was created
[{
    params ["_mast"];
    if (isNull _mast) exitWith {};

    private _stakes = [];
    {
        _x params ["_way", "_top", "_end"];
        private _hits = lineIntersectsSurfaces [_mast modelToWorldWorld _top, _mast modelToWorldWorld _end, _mast, objNull, true, 1, "GEOM", "NONE"];
        if (_hits isNotEqualTo []) then {
            _stakes pushBack [(_hits select 0) select 0, _mast vectorModelToWorld _way];
        };
    } forEach ([typeOf _mast] call FUNC(getMastRopes));
    [QGVAR(placeStakes), [_mast, _stakes]] call CBA_fnc_serverEvent;
}, [_mast], 0.5] call CBA_fnc_waitAndExecute;
