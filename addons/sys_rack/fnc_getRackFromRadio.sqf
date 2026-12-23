#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Returns the rack id if a radio is currently mounted.
 *
 * Arguments:
 * 0: Radio ID <STRING>
 *
 * Return Value:
 * rack ID or "" if radio is not a rack <STRING>
 *
 * Example:
 * ["ACRE_PRC152_ID_1"] call tre_sys_rack_fnc_getRackFromRadio
 *
 * Public: No
 */

params ["_radioId"];

private _rackId = GVAR(mountedRadioRacks) getOrDefault [toLower _radioId, ""];
if (_rackId isEqualTo "") exitWith {""};

// The radio may have been unmounted, or the rack collected, since it was indexed
if (!HASH_HASKEY(EGVAR(sys_data,radioData),_rackId) || {([_rackId] call FUNC(getMountedRadio)) != _radioId}) exitWith {""};

_rackId
