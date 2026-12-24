#include "script_component.hpp"
/*
 * Author: TRE
 * Creates the guy stakes of an antenna mast. Runs on the server.
 *
 * Arguments:
 * 0: Mast <OBJECT>
 * 1: For each stake its position ASL and the direction away from the mast <ARRAY>
 *
 * Return Value:
 * None
 *
 * Example:
 * [_mast, [[_position, [1, 0, 0]]]] call tre_sys_gsa_fnc_placeStakes
 *
 * Public: No
 */

params ["_mast", "_stakes"];

// Packed or destroyed meanwhile
if (!alive _mast) exitWith {};

private _model = getText (configOf _mast >> QGVAR(stakeModel));
if (_model == "") exitWith {};
// Simple objects are created from a path without the leading backslash
if (_model select [0, 1] == "\") then { _model = _model select [1]; };

_mast setVariable [QGVAR(stakes), _stakes apply {
    _x params ["_position", "_outward"];
    private _stake = createSimpleObject [_model, _position];
    _stake setVectorDirAndUp [
        vectorNormalized (_outward vectorDiff [0, 0, MAST_STAKE_LEAN]),
        vectorNormalized ([0, 0, 1] vectorAdd (_outward vectorMultiply MAST_STAKE_LEAN))
    ];
    _stake
}];
