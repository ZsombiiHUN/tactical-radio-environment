#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Handles a unit broadcasting a message through all intercom stations.
 *
 * Arguments:
 * 0: Vehicle with intercom <OBJECT>
 * 1: Unit broadcasting <OBJECT>
 * 2: Intercom network <NUMBER>
 * 3: Is broadcasting <BOOL>
 *
 * Return Value:
 * None
 *
 * Example:
 * [(vehicle acre_player), acre_player, true] call tre_sys_intercom_fnc_handleBroadcasting
 *
 * Public: No
 */

params ["_vehicle", "_unit", "_intercomNetwork", "_isBroadcasting"];

if (_isBroadcasting && {IS_MUTED(_unit)}) exitWith {}; // Unconscious: cannot broadcast on the intercom

private _broadcastConfig = _vehicle getVariable [QGVAR(broadcasting), []];
GVAR(broadcastKey) = _isBroadcasting;
GVAR(broadcastVehicle) = [objNull, _vehicle] select _isBroadcasting;

private _changes = false;
{
    if ((_intercomNetwork == _forEachIndex || {_intercomNetwork == ALL_INTERCOMS})) then {
        if (_isBroadcasting) then {
            _broadcastConfig set [_forEachIndex, [_isBroadcasting, _unit]];
            _changes = true;
        } else {
            // Releasing the key or leaving the seat does not end the broadcast of somebody who took over
            private _broadcaster = (_broadcastConfig param [_forEachIndex, []]) param [1, objNull];
            if (_intercomNetwork != ALL_INTERCOMS || {_broadcaster == _unit} || {isNull _broadcaster}) then {
                _broadcastConfig set [_forEachIndex, [_isBroadcasting, objNull]];
                _changes = true;
            };
        };
    };
} forEach (_vehicle getVariable [QGVAR(intercomNames), []]);

// Only broadcast if changes have been made.
// TODO: Remove synchronisation once intercom system has been converted to components and unique IDs.
//       It will help in reduce the bandwith, since information will be exchanged through the TS plugin.
if (_changes) then {
    if (vehicle _unit == _vehicle) then {
        [_vehicle, _unit] call FUNC(updateVehicleInfoText);
    };
    _vehicle setVariable [QGVAR(broadcasting), _broadcastConfig, true];
};

if (!_isBroadcasting) then { // Also when the vehicle is gone
    ["stopIntercomSpeaking", ""] call EFUNC(sys_rpc,callRemoteProcedure);
} else {
    if (_changes) then {
        ["startIntercomSpeaking", ""] call EFUNC(sys_rpc,callRemoteProcedure);
    };
};
