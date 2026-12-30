#include "script_component.hpp"
/*
 * Author: TRE contributors
 * Gives the racks and rack radios that a client had not finished setting up when it left to another player. Waits for
 * one if nobody else is connected. The IDs for the radios the leaving player carried are free again.
 *
 * Arguments:
 * 0: Owner ID of the client that left <NUMBER>
 *
 * Return Value:
 * None
 *
 * Example:
 * [3] call tre_sys_server_fnc_reassignSetups
 *
 * Public: No
 */

params ["_ownerId"];

private _getPlayer = {
    params ["", "_ownerId"];
    // The leaving player's unit can still be there. Somebody who is still loading would miss the event.
    private _players = ([] call CBA_fnc_players) select {
        (owner _x) != _ownerId && {local _x || {(owner _x) in EGVAR(sys_data,syncedClients)}}
    };
    _players param [0, objNull]
};

{
    private _setup = GVAR(pendingSetups) get _x;
    if ((_setup select 5) != _ownerId) then { continue };
    if ((_setup select 0) == QEGVAR(sys_radio,returnRadioId)) then {
        [_x] call FUNC(releaseId);
        continue
    };
    _setup set [5, -1];

    [{
        params ["_id", "", "_getPlayer"];
        !(_id in GVAR(pendingSetups)) || {!isNull (_this call _getPlayer)}
    }, {
        params ["_id", "", "_getPlayer"];
        private _setup = GVAR(pendingSetups) getOrDefault [_id, []];
        if (_setup isEqualTo []) exitWith {};
        if (isNull (_setup select 1)) exitWith { [_id] call FUNC(releaseId) }; // The vehicle is gone

        _setup set [5, owner (_this call _getPlayer)];
        INFO_2("The player who was setting up %1 left, player %2 takes over.",_id,_setup select 5);
        [_setup select 0, _setup select [1, 6]] call CALLSTACK(CBA_fnc_globalEvent);
    }, [_x, _ownerId, _getPlayer]] call CBA_fnc_waitUntilAndExecute;
} forEach (keys GVAR(pendingSetups));
