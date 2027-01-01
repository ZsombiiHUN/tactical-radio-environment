#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * This will add a rack to a vehicle.
 *
 * Arguments:
 * 0: Vehicle <OBJECt>
 * 1: Base classname of the rack (Without ID) <STRING>
 * 2: Rackname - this is diplayed to the user. Ideally short <STRING>
 * 3: Rack short name - displayed in GUI information. Max 4 characters <STRING>
 * 4: Is mounted radio removable <BOOL> (default: true)
 * 5: Access - Determines who can use the rack <ARRAY> (default: ["inside"])
 * 6: Disabled positions - Blacklist rack use positions <ARRAY> (default: [])
 * 7: Stashed radio - Does the rack start with a radio in it <STRING> (default: "")
 * 8: Components <ARRAY> (default: [])
 * 9: Connected intercoms <ARRAY> (default: [])
 * 10: Number of racks the vehicle is being initialized with, 0 for a rack added to an initialized vehicle <NUMBER> (default: 0)
 *
 * Return Value:
 * None
 *
 * Example:
 * [cursorTarget, "ACRE_VRC110", "Dash", true, [["driver"], ["commander"], ["gunner"]], [], "ACRE_PRC152", [], ["crew"]] call tre_sys_rack_fnc_addRack
 *
 * Public: No
 */

params ["_vehicle", "_rackClassname", "_rackName", "_rackShortName", ["_isRadioRemovable", true], ["_allowed", ["inside"]], ["_disabled", []], ["_mountedRadio",""], ["_defaultComponents", []], ["_intercoms",[]], ["_racksToInitialize", 0]];

// Request RACK ID. The server sends the rack's configuration back with it, so that whoever sets up the rack has it.
private _rackConfiguration = [_rackClassname, _rackName, _rackShortName, _isRadioRemovable, _allowed, _disabled, _mountedRadio, _defaultComponents, _intercoms];
["acre_getRadioId", [_vehicle, _rackClassname, QGVAR(returnRackId), "", clientOwner, [_rackConfiguration, _racksToInitialize]]] call CALLSTACK(CBA_fnc_serverEvent);
