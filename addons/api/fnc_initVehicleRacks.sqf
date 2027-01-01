#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Initialises all racks in the vehicle. Must be executed in the server. If no condition is specified,
 * the radio will be configured to match the vehicle preset defined using tre_api_fnc_setVehicleRacksPreset
 * or the preset of the first player that matches the given condition if the vehicle preset is not defined.
 *
 * Arguments:
 * 0: Vehicle <OBJECT>
 * 1: Condition called with argument "_unit". If a longer function is given, it should be precompiled. <CODE> (default: {})
 *
 * Return Value:
 * Setup successful <BOOL>
 *
 * Example:
 * [cursorTarget, {}] call tre_api_fnc_initVehicleRacks
 *
 * Public: Yes
 */

params [
    ["_vehicle", objNull, [objNull]],
    ["_condition", {}, [{}]]
];

if (!isServer) exitWith {
    WARNING("Function must be called on the server.");
    false
};

if (isNull _vehicle) exitWith {
    WARNING_1("Trying to initialize undefined vehicle %1",_vehicle);
    false
};

if ([_vehicle] call FUNC(areVehicleRacksInitialized)) exitWith {
    WARNING_1("Vehicle %1 is already initialised",_vehicle);
    false
};

// Not in this frame, to prevent issues if the function is called in a 3DEN init box. A player must do the action of
// initialising a rack: on a server without players this waits for the first one.
[{
    params ["_vehicle", "_condition"];
    isNull _vehicle || {!isNull ([_condition] call FUNC(getRackPlayer))}
}, {
    params ["_vehicle", "_condition"];

    if (isNull _vehicle) exitWith {}; // Deleted in the meantime

    // Somebody got in while this was waiting, which initialises the racks as well
    if ([_vehicle] call FUNC(areVehicleRacksInitialized)) exitWith {};

    private _player = [_condition] call FUNC(getRackPlayer);
    [QEGVAR(sys_rack,initVehicleRacks), [_vehicle], _player] call CBA_fnc_targetEvent;
}, [_vehicle, _condition]] call CBA_fnc_waitUntilAndExecute;

true
