#include "script_component.hpp"
/*
 * Author: TRE
 * Remembers the rack a radio was mounted in, for fnc_getRackFromRadio. Must be called on every write of a rack's
 * "mountedRadio" state. Unmounting needs no call: the lookup checks the rack's current state.
 *
 * Arguments:
 * 0: Rack ID <STRING>
 * 1: Mounted radio ID, "" for an empty rack <STRING>
 *
 * Return Value:
 * None
 *
 * Example:
 * ["ACRE_VRC110_ID_1", "ACRE_PRC152_ID_1"] call tre_sys_rack_fnc_indexMountedRadio
 *
 * Public: No
 */

params ["_rackId", "_radioId"];

if (_radioId isEqualTo "") exitWith {};

// Data events use lower case IDs, callers of the lookup expect the class name as it is in the config
GVAR(mountedRadioRacks) set [toLower _radioId, configName (configFile >> "CfgVehicles" >> _rackId)];
