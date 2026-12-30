#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Handles the return of a unique ID for a new rack from the server.
 *
 * Arguments:
 * 0: Vehicle rack is attached to <OBJECT>
 * 1: Unique rack ID <STRING>
 * 2: Unique ID Number <NUMBER>
 * 3: Replacement ID - if the rack is replacing an older rack <STRING>
 * 4: Owner ID of the client that sets up the rack <NUMBER>
 * 5: Rack configuration and number of racks to initialize, see fnc_addRackOnReturn <ARRAY>
 *
 * Return Value:
 * None
 *
 * Example:
 * [ARGUMENTS] call tre_sys_rack_fnc_onReturnRackId
 *
 * Public: No
 */

LOG("HIT CALLBACK");

params ["_entity", "_class", "_returnIdNumber", "_replacementId", "_requester", "_setup"];

private _dataHash = HASH_CREATE;

// diag_log text format ["tre_sys_data_radioData: %1", tre_sys_data_radioData];

HASH_SET(EGVAR(sys_data,radioData),_class,_dataHash);
private _idRelation = [_entity, _entity];
HASH_SET(EGVAR(sys_server,objectIdRelationTable),_class,_idRelation);
if (_replacementId != "") then {
    private _radioData = HASH_GET(EGVAR(sys_data,radioData),_replacementId);
    HASH_SET(EGVAR(sys_data,radioData),_class,HASH_COPY(_radioData));
};

// Only the client that asked for the rack sets it up, or the one the server picked after that client left
if (_requester != clientOwner) exitWith {};

//Add to vehicle
([_entity, _class] + _setup) call FUNC(addRackOnReturn);

["acre_acknowledgeId", [_class, acre_player]] call CALLSTACK(CBA_fnc_serverEvent);
