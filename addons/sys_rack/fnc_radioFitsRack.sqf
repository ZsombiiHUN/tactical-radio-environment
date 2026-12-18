#include "script_component.hpp"
/*
 * Author: TRE contributors
 * Whether a radio can be mounted in an empty rack: the rack's base class is in the radio's CfgWeapons tre_racks[].
 * Used by the racks' mountableRadio functions.
 *
 * Arguments:
 * 0: Unique rack ID <STRING>
 * 1: Unique radio ID <STRING>
 *
 * Return Value:
 * Mountable <BOOL>
 *
 * Example:
 * ["ACRE_VRC110_ID_1", "ACRE_PRC152_ID_1"] call tre_sys_rack_fnc_radioFitsRack
 *
 * Public: No
 */

params ["_rackId", "_radioId"];

if (([_rackId] call FUNC(getMountedRadio)) != "") exitWith {false}; // If a radio is already mounted we can't mount another.

private _rackClass = toLower ([_rackId] call FUNC(getRackBaseClassname));
private _radioClass = BASE_CLASS_CONFIG(_radioId);
private _racks = getArray (configFile >> "CfgWeapons" >> _radioClass >> "tre_racks") apply {toLower _x};

_rackClass in _racks
