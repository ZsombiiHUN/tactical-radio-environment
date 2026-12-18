#include "..\script_component.hpp"
/*
 * Author: ACRE2Team
 * Check if the radio is mountable in AN/VRC110 rack.
 *
 * Arguments:
 * 0: Unique rack ID <STRING>
 * 1: Event type <STRING> (Unused)
 * 2: Event data with unique radio ID <STRING>
 * 3: Radio data <ARRAY> (Unused)
 *
 * Return Value:
 * Is radio mountable <BOOL>
 *
 * Example:
 * [cursorTarget] call tre_sys_rack_fnc_vrc110MountableRadio
 *
 * Public: No
 */

params ["_rackId", "", "_eventData", ""];

// The radio's CfgWeapons tre_racks[] lists the racks it fits
[_rackId, _eventData] call FUNC(radioFitsRack)
