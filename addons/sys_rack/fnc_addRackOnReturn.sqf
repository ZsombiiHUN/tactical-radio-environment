#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Handles setting up the rack once a unique ID has been returned by the server
 *
 * Arguments:
 * 0: Vehicle <OBJECT>
 * 1: Rack ID <STRING>
 * 2: Rack configuration, see fnc_addRack <ARRAY>
 * 3: Number of racks the vehicle is being initialized with, 0 if it already is <NUMBER>
 *
 * Return Value:
 * None
 *
 * Example:
 * [vehicle2, "ACRE_VRC110_ID_1", ["ACRE_VRC110", "Dash", "Dash", true, ["inside"], [], "ACRE_PRC152", [], []], 0] call tre_sys_rack_fnc_addRackOnReturn
 *
 * Public: No
 */

params ["_vehicle", "_rackId", "_rackConfiguration", "_racksToInitialize"];

private _rack = createVehicle [_rackId, [-1000,-1000,-1000], [], 0, "CAN_COLLIDE"];
_rack enableSimulation false;
if (isNull _rack) exitWith {
    WARNING_2("Error creating rack '%2' for vehicle %1",str _vehicle,_rackId);
};

private _vehicleRacks = _vehicle getVariable [QGVAR(vehicleRacks), []];
_vehicleRacks pushBackUnique _rackId;
_vehicle setVariable [QGVAR(vehicleRacks), _vehicleRacks, true];
_rack setVariable [QGVAR(rackVehicle), _vehicle, true];

// Initialize the Rack Component
[_rackId, "initializeComponent", _rackConfiguration + [_vehicle]] call EFUNC(sys_data,dataEvent);

private _mountedRadio = _rackConfiguration select 6;
if (_mountedRadio != "" && {getNumber (configFile >> "CfgWeapons" >> _mountedRadio >> "acre_hasUnique") == 1}) then {
    //Init the radio
    ["acre_getRadioId", [_rack, _mountedRadio, QGVAR(returnRadioId), "", clientOwner]] call CALLSTACK(CBA_fnc_serverEvent);
};

private _allRacksAdded = count _vehicleRacks >= _racksToInitialize; // 0 to initialize: a single rack added by the API
if (_racksToInitialize > 0 && {_allRacksAdded}) then {
    _vehicle setVariable [QGVAR(initialized), true, true];
};

// Whoever sets up the racks connects them to the intercom, also when nobody is in the vehicle
if (_allRacksAdded) then {
    [_vehicle] call FUNC(configureRackIntercom);

    if (hasInterface && {vehicle acre_player == _vehicle}) then {
        [_vehicle, acre_player] call EFUNC(sys_intercom,updateVehicleInfoText);
    };
};
