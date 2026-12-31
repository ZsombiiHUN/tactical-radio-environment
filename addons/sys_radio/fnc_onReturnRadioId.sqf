#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Handles the return of a unique radio ID from the server: the player's client sets the radio up and confirms the ID, or
 * gives the ID back if there is nothing to set up any more.
 *
 * Arguments:
 * 0: Player <OBJECT>
 * 1: Unique radio ID <STRING>
 * 2: Return ID number <NUMBER>
 * 3: ID of the radio this one replaces, "" for a new radio <STRING>
 * 4: Owner ID of the client that sets up the radio <NUMBER>
 *
 * Return Value:
 * None
 *
 * Example:
 * [player, "acre_prc343_id_2", 2, "", clientOwner] call tre_sys_radio_fnc_onReturnRadioId
 *
 * Public: No
 */

LOG("HIT CALLBACK");

params ["_player", "_class", "", "_replacementId", "_requester"];

[_class, _replacementId] call EFUNC(sys_data,createRadioData);
private _idRelation = [_player, _player];
HASH_SET(EGVAR(sys_server,objectIdRelationTable),_class,_idRelation);

if (_requester != clientOwner) exitWith {};

GVAR(requestingNewId) = false;

private _isNew = _replacementId isEqualTo "";
private _oldRadio = [_replacementId, BASECLASS(_class)] select _isNew;
private _weapons = [];
if (_player == acre_player) then { _weapons = [acre_player] call EFUNC(sys_core,getGear); };

// A loadout with this very ID was applied while the answer was on its way: that radio is set up where it is
private _alreadyCarried = _isNew && {(toLower _class) in _weapons};

if (!_alreadyCarried && {!((toLower _oldRadio) in _weapons)}) exitWith {
    // Removed by a gear script or dropped, or the player is another unit now (respawn, remote control)
    WARNING_3("Radio ID %1 is given back, there is no %2 in the inventory any more: %3",_class,_oldRadio,_weapons);
    [QEGVAR(sys_server,releaseId), [_class]] call CALLSTACK(CBA_fnc_serverEvent);
};

if (_isNew) then {
    // initialize the new radio
    private _preset = [BASECLASS(_class)] call EFUNC(sys_data,getRadioPresetName);
    [_class, _preset] call FUNC(initDefaultRadio);
    if (acre_player isEqualTo player) then {
        [_class, BASECLASS(_class)] call FUNC(restoreAudio);
        [_class] call FUNC(restoreChannel);
    };

    if (!_alreadyCarried) then {
        [acre_player, _oldRadio, _class] call EFUNC(sys_core,replaceGear);
    };
    // A new radio does not take over from the one in use
    if !([_weapons] call FUNC(hasActiveRadio)) then {
        [_class] call EFUNC(sys_radio,setActiveRadio);
    };
} else {
    [acre_player, _oldRadio, _class] call EFUNC(sys_core,replaceGear);
    if (_replacementId == ACRE_ACTIVE_RADIO) then {
        if (!isDedicated && {isServer}) then {
            // need to delay setting the active radio out a frame because
            // on a self hosted, this executes before the last gear check
            // and Arma delays comitting gear changes till the next frame
            // so currently, even though we removed the old radio, it will
            // still show up in the gear list in this frame.
            [{
                [_this] call EFUNC(sys_radio,setActiveRadio);
            }, _class] call CBA_fnc_execNextFrame;
        } else {
            [_class] call EFUNC(sys_radio,setActiveRadio);
        };
    };
};

GVAR(noRadioIds) deleteAt (toLower BASECLASS(_class));
["acre_acknowledgeId", [_class, acre_player]] call CALLSTACK(CBA_fnc_serverEvent);
