#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Updates the open radio state.
 *
 * Arguments:
 * 0: Radio to update <STRING>
 * 1: Radio opened state <BOOL>
 * 2: Unit <OBJECT>
 *
 * Return Value:
 * None
 *
 * Example:
 * ["acre_prc152_id_1", false, acre_player] call tre_sys_server_fnc_openRadioUpdateState
 *
 * Public: No
 */

params ["_radioId", "_radioIsOpened", "_unit"];

// Check first if the radio is opened by somebody else
private _radioOpenedBy = HASH_GET(GVAR(radioOpenedBy),_radioId);
if (isNil "_radioOpenedBy") then {_radioOpenedBy = objNull};

// Nobody has it open (a dead player no longer does), or it is the same player
if (!alive _radioOpenedBy || {_radioOpenedBy == _unit}) then {
    private _newState = objNull;
    if (_radioIsOpened) then {
        _newState = _unit;
    };
    HASH_SET(GVAR(radioOpenedBy),_radioId,_newState);
};
