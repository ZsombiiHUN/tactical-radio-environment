#include "script_component.hpp"
/*
 * Author: TRE
 * Server: what the Zeus radio modules ask for. Taken only from a Zeus, a logged-in admin or the server itself, and
 * every value is checked. Kept setups are public, so players who respawn or join later find them (fnc_applyKept).
 *
 * Arguments:
 * 0: "setup", "forget", "check", "presets" or "vehicle" <STRING>
 * 1: Values of the request <ARRAY>
 *
 * Return Value:
 * Accepted <BOOL>
 *
 * Example:
 * ["forget", []] call tre_sys_radiosetup_fnc_serverRequest
 *
 * Public: No
 */

params [["_request", "", [""]], ["_values", [], [[]]]];

if (!isServer) exitWith {false};
private _sender = [clientOwner, remoteExecutedOwner] select isRemoteExecuted;
if (isRemoteExecuted && {!([_sender, ""] call EFUNC(sys_jamming,serverMayChange))}) exitWith {
    WARNING_2("Zeus radio request %1 from client %2 refused: not a Zeus or an admin",_request,_sender);
    ["refused", []] remoteExecCall [QFUNC(showResult), _sender];
    false
};

switch (_request) do {
    case "setup": {
        if !(_values call FUNC(validSetup)) exitWith {
            WARNING_1("Zeus radio setup from client %1 refused: a value is wrong",_sender);
            ["refused", []] remoteExecCall [QFUNC(showResult), _sender];
            false
        };
        _values params ["_assignments", "_options"];
        _options params ["_mode", "_keep", "_keys", "_notify"];

        private _count = 0;
        {
            private _unit = _x;
            private _index = _assignments findIf {[_x select 0, _unit] call FUNC(matches)};
            if (_index != -1) then {
                [_assignments select _index select 1, _mode, _keys, _notify, _sender] remoteExecCall [QFUNC(applySetup), _unit];
                _count = _count + 1;
            };
        } forEach ([] call FUNC(players));

        if (_keep) then {
            private _scopes = _assignments apply {_x select 0};
            GVAR(keptSetups) = (GVAR(keptSetups) select {!((_x select 0) in _scopes)}) + (_assignments apply {[_x select 0, _x select 1, _mode, _keys, _notify]});
            publicVariable QGVAR(keptSetups);
        };
        ["sent", [_count]] remoteExecCall [QFUNC(showResult), _sender];
        true
    };
    case "forget": {
        GVAR(keptSetups) = [];
        publicVariable QGVAR(keptSetups);
        true
    };
    case "check": {
        _values params [["_unit", objNull, [objNull]]];
        if (!isPlayer _unit) exitWith {false};
        [_sender] remoteExecCall [QFUNC(sendCheck), _unit];
        true
    };
    case "presets": {
        _values params [["_unit", objNull, [objNull]]];
        if (!isPlayer _unit) exitWith {false};
        [_sender] remoteExecCall [QFUNC(sendPresets), _unit];
        true
    };
    case "vehicle": {
        _values params [["_vehicle", objNull, [objNull]], ["_class", "", [""]]];
        private _racks = getArray (configFile >> "CfgWeapons" >> _class >> "tre_racks");
        if (_racks isEqualTo [] || {!alive _vehicle} || {!(_vehicle isKindOf "LandVehicle" || {_vehicle isKindOf "Air"} || {_vehicle isKindOf "Ship"})}) exitWith {false};
        // Racks look different for a vehicle nobody has used yet: those of its config come first
        private _new = !([_vehicle] call EFUNC(api,areVehicleRacksInitialized));
        private _added = [_vehicle, [_racks select 0, LLSTRING(rackName), "Zeus", false, ["inside"], [], _class, [], []], _new] call EFUNC(api,addRackToVehicle);
        [["refused", "vehicle"] select _added, []] remoteExecCall [QFUNC(showResult), _sender];
        _added
    };
    default {false};
}
