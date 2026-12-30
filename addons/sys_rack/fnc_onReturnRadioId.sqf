#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Used to catch the return for a radio being initialized in a Rack
 *
 * Arguments:
 * 0: Rack object <OBJECT>
 * 1: Rack class <STRING>
 * 2: Unique ID number <NUMBER>
 * 3: Replacement ID, not used <STRING>
 * 4: Owner ID of the client that sets up the radio <NUMBER>
 *
 * Return Value:
 * None
 *
 * Example:
 * [ARGUMENTS] call tre_sys_rack_fnc_onReturnRadioId
 *
 * Public: No
 */

params ["_rackObject", "_class", "_returnIdNumber", "", "_requester"];

private _dataHash = HASH_CREATE;

HASH_SET(EGVAR(sys_data,radioData),_class,_dataHash);
private _idRelation = [_rackObject, _rackObject];
HASH_SET(EGVAR(sys_server,objectIdRelationTable),_class,_idRelation);

// Only the client that asked for the radio sets it up, or the one the server picked after that client left
if (_requester != clientOwner) exitWith {};

private _vehicle = _rackObject getVariable [QGVAR(rackVehicle), _rackObject];
private _baseRadio = BASECLASS(_class);
private _rackId = typeOf _rackObject;

if (_baseRadio == GET_STATE_RACK(_rackId,"mountedRadio")) then {
    // Add a new radio based on the id we just got
    TRACE_2("Adding radio",_class,_baseRadio);

    // Initialize the new radio
    private _preset = _vehicle getVariable [QGVAR(vehicleRacksPreset), ""];
    if (_preset isEqualTo "") then {
        _preset = [BASECLASS(_class)] call EFUNC(sys_data,getRadioPresetName);
    };
    [_class, _preset] call EFUNC(sys_radio,initDefaultRadio);

    //Mount the radio into the rack.
    [_rackId, _class] call FUNC(mountRadio);
} else {
    WARNING_2("Radio ID %1 for a vehicle rack was returned for a non-existent base class (%2).",_class,_baseRadio);
};

["acre_acknowledgeId", [_class, acre_player]] call CALLSTACK(CBA_fnc_serverEvent);
