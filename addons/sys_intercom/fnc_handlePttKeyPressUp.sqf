#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Used to handle a key up for intercom PTT transmission.
 *
 * Arguments:
 * 0: Action <NUMBER>
 *
 * Return Value:
 * Handled <BOOL>
 *
 * Example:
 * [] call tre_sys_intercom_fnc_handlePttKeyPressUp
 *
 * Public: No
 */

params ["_action"];

// Only what was started is stopped, also when the player is out of the vehicle or a spectator by now
if !([GVAR(intercomPttKey) || {acre_player getVariable [QGVAR(intercomPTT), false]}, GVAR(broadcastKey)] select _action) exitWith { true };

switch (_action) do {
    case ACTION_INTERCOM_PTT: {[acre_player, false] call FUNC(handleIntercomActivation);};
    case ACTION_BROADCAST: {[GVAR(broadcastVehicle), acre_player, ALL_INTERCOMS, false] call FUNC(handleBroadcasting);};
};

private _vehicle = vehicle acre_player;
if (_vehicle != acre_player) then {
    [_vehicle, acre_player] call FUNC(updateVehicleInfoText);
};

true
