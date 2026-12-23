#include "script_component.hpp"
/*
 * Author: TRE
 * Drives the guy stakes of a new antenna mast into the ground where its ropes reach it, and removes them with the
 * mast. Runs on the server for every mast, also ones placed in Eden, by Zeus or by a script.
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

if (!isServer) exitWith {};

_mast addEventHandler ["Deleted", {
    params ["_mast"];
    { deleteVehicle _x } forEach (_mast getVariable [QGVAR(stakes), []]);
}];

// The mast gets its position after it was created
[{
    params ["_mast"];
    if (isNull _mast) exitWith {};

    private _config = configOf _mast;
    private _model = getText (_config >> QGVAR(stakeModel));
    if (_model == "") exitWith {};
    // Simple objects are created from a path without the leading backslash
    if (_model select [0, 1] == "\") then { _model = _model select [1]; };
    private _ropeHeight = getNumber (_config >> QGVAR(ropeHeight));
    private _radius = getNumber (_config >> QGVAR(ropeRadius));

    private _stakes = [];
    {
        private _way = [sin _x, cos _x, 0];
        private _top = [0, 0, _ropeHeight];
        private _foot = _way vectorMultiply _radius;
        // The ropes of the model go on below the base, see extras/models/oe254
        private _end = _foot vectorAdd ((_foot vectorDiff _top) vectorMultiply (MAST_ROPE_BELOW / _ropeHeight));
        private _hits = lineIntersectsSurfaces [_mast modelToWorldWorld _top, _mast modelToWorldWorld _end, _mast, objNull, true, 1, "GEOM", "NONE"];
        if (_hits isNotEqualTo []) then {
            private _outward = _mast vectorModelToWorld _way;
            private _stake = createSimpleObject [_model, (_hits select 0) select 0];
            _stake setVectorDirAndUp [
                vectorNormalized (_outward vectorDiff [0, 0, MAST_STAKE_LEAN]),
                vectorNormalized ([0, 0, 1] vectorAdd (_outward vectorMultiply MAST_STAKE_LEAN))
            ];
            _stakes pushBack _stake;
        };
    } forEach [45, 135, 225, 315];
    _mast setVariable [QGVAR(stakes), _stakes];
}, [_mast], 0.5] call CBA_fnc_waitAndExecute;
