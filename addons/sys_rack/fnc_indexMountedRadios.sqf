#include "script_component.hpp"
/*
 * Author: TRE
 * Rebuilds the index of mounted radios from the radio data, after all of it was replaced (join in progress).
 *
 * Arguments:
 * None
 *
 * Return Value:
 * None
 *
 * Example:
 * [] call tre_sys_rack_fnc_indexMountedRadios
 *
 * Public: No
 */

GVAR(mountedRadioRacks) = createHashMap;

{
    private _mountedRadio = HASH_GET(HASH_GET(EGVAR(sys_data,radioData),_x),"mountedRadio");
    if (!isNil "_mountedRadio") then { // Only racks have this state
        [_x, _mountedRadio] call FUNC(indexMountedRadio);
    };
} forEach HASH_KEYS(EGVAR(sys_data,radioData));
