#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * This function is used to start initializing a radio for the intended player. The callback is used to complete the process.
 *
 * Arguments:
 * 0: Entity game object <OBJECT>
 * 1: Radio base classname <STRING>
 * 2: CBA event name that is triggered when complete <STRING>
 * 3: Replacement ID - Use this when copying data from another radio <STRING> (default: "")
 * 4: Owner ID of the client that sets up a rack or its radio, passed on to the callback <NUMBER> (default: -1)
 * 5: What that client needs for it, passed on to the callback <ARRAY> (default: [])
 *
 * Return Value:
 * None
 *
 * Example:
 * [acre_player,"acre_prc152","tre_sys_radio_returnRadioId"] call tre_sys_server_fnc_onGetRadioId
 *
 * Public: No
 */

params["_entity", "_class", "_callback", ["_replacementId",""], ["_requester", -1], ["_setup", []]];

// Two players who get in at the same moment both start to initialize the racks: the first one does it
if (_setup param [1, 0] > 0 && {
    [_entity] call EFUNC(api,areVehicleRacksInitialized) || {
        (values GVAR(pendingSetups)) findIf {(_x select 1) isEqualTo _entity && {(_x select 5) != _requester}} != -1
    }
}) exitWith {};

if (getNumber (configFile >> "CfgWeapons" >> _class >> "acre_hasUnique") == 0 && getNumber(configFile >> "CfgVehicles" >> _class >> "acre_hasUnique") == 0) then {
    _class = BASECLASS(_class);
};

private _ret = [_class] call FUNC(getRadioId);
if (_ret != -1) then {
    private _uniqueClass = format["%1_id_%2", toLower(_class), _ret];

    if !(_uniqueClass in GVAR(masterIdList)) then {
        GVAR(masterIdList) pushBack _uniqueClass;
        if (isServer) then {
            private _dataHash = HASH_CREATE;
            if (_replacementId != "") then {
                _dataHash = HASH_COPY(HASH_GET(EGVAR(sys_data,radioData),_replacementId));
            };
            HASH_SET(EGVAR(sys_data,radioData),_uniqueClass,_dataHash);
        };
        TRACE_1("callback=",_callback);
        GVAR(unacknowledgedIds) pushBack _uniqueClass;
        HASH_SET(GVAR(unacknowledgedTable),_uniqueClass,time);
        HASH_SET(GVAR(masterIdTable),_uniqueClass,[ARR_2(acre_player,acre_player)]);
        if (_requester != -1) then {
            // Kept until the setup is confirmed, somebody else has to do it if this client leaves (fnc_reassignSetups)
            GVAR(pendingSetups) set [_uniqueClass, [_callback, _entity, _uniqueClass, _ret, _replacementId, _requester, _setup]];
        };
        [_callback, [_entity, _uniqueClass, _ret, _replacementId, _requester, _setup]] call CALLSTACK(CBA_fnc_globalEvent);
        // GVAR(waitingForIdAck) = true;
    };
} else {
    WARNING_1("All IDs for class %1 are taken!",_class);
    // Answer the player's radio monitor, which would wait for the ID. A duplicate that is not replaced keeps its ID.
    if (_callback == QEGVAR(sys_radio,returnRadioId) && {_replacementId == ""}) then {
        [QEGVAR(sys_radio,noRadioId), [_entity, _class], _entity] call CBA_fnc_targetEvent;
    };
};
