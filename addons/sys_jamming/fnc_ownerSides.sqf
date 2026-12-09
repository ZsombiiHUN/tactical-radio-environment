#include "script_component.hpp"
/*
 * Author: TRE
 * Side of whoever is in a jammer's object or carries it: the unit itself, or the vehicle's effective commander.
 *
 * Arguments:
 * 0: Jammer object <OBJECT>
 *
 * Return Value:
 * [side], or [] when nobody alive is in it <ARRAY>
 *
 * Example:
 * [ewTruck] call tre_sys_jamming_fnc_ownerSides
 *
 * Public: No
 */

params [["_object", objNull, [objNull]]];

private _owner = [effectiveCommander _object, _object] select (_object isKindOf "CAManBase");
[[], [side group _owner]] select (!isNull _owner && {alive _owner})
