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

// UM may enter spectator mode before the mute monitor releases a held key.
if (ACRE_IS_SPECTATOR && {
    !([acre_player getVariable [QGVAR(intercomPTT), false], GVAR(broadcastKey)] select _action)
}) exitWith { true };

private _vehicle = vehicle acre_player;

if (_vehicle == acre_player) exitWith { true };

switch (_action) do {
    case ACTION_INTERCOM_PTT: {[acre_player, false] call FUNC(handleIntercomActivation);};
    case ACTION_BROADCAST: {[_vehicle, acre_player, ALL_INTERCOMS, false] call FUNC(handleBroadcasting);};
};

[_vehicle, acre_player] call FUNC(updateVehicleInfoText);

true
