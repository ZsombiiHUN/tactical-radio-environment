#include "script_component.hpp"
/*
 * Author: TRE
 * Returns the four guy ropes of an antenna mast in the coordinates of its model.
 *
 * Arguments:
 * 0: Class name of the mast <STRING>
 *
 * Return Value:
 * For each rope its direction, its top and its lowest end <ARRAY>
 *
 * Example:
 * ["TRE_OE254"] call tre_sys_gsa_fnc_getMastRopes
 *
 * Public: No
 */

params ["_mastClass"];

private _config = configFile >> "CfgVehicles" >> _mastClass;
private _ropeHeight = getNumber (_config >> QGVAR(ropeHeight));
private _radius = getNumber (_config >> QGVAR(ropeRadius));
private _top = [0, 0, _ropeHeight];

[45, 135, 225, 315] apply {
    private _way = [sin _x, cos _x, 0];
    private _foot = _way vectorMultiply _radius;
    // The ropes of the model go on below the base, see extras/models/oe254
    [_way, _top, _foot vectorAdd ((_foot vectorDiff _top) vectorMultiply (MAST_ROPE_BELOW / _ropeHeight))]
}
