#include "script_component.hpp"
/*
 * Author: TRE
 * Server: changes the global jammers, for the server itself (fnc_addJammer, fnc_removeJammer, fnc_setJammerState) or for
 * a client (fnc_serverRequest). The server publishes the list to everyone, joining players included.
 *
 * A client's request is trusted no further than Arma vouches for it:
 * - an added jammer is checked again (fnc_validateJammer), and its ID must carry the client's owner ID, so a client
 *   cannot take over or overwrite another jammer's ID; it is recorded as the client's;
 * - a jammer is switched or removed only by its owner, the server (and its scripts and Eden modules), a logged-in
 *   admin or a Zeus;
 * - a client may own up to OWNED_MAX global jammers and send REQUEST_MAX requests per REQUEST_WINDOW s;
 * - the setting tre_sys_jamming_clientJammers decides whether clients may add jammers at all (anyone, only a Zeus or
 *   logged-in admin, nobody).
 * Refused requests are logged on the server, and on the client that sent them (fnc_requestRefused).
 *
 * Arguments:
 * 0: Owner ID of the machine that asks, SERVER_OWNER for the server itself <NUMBER>
 * 1: Request: "add", "state" or "remove" <STRING>
 * 2: Jammer ID <STRING>
 * 3: "add": jammer entry (fnc_addJammer); "state": on <ARRAY, BOOL>
 *
 * Return Value:
 * Done <BOOL>
 *
 * Example:
 * [2, "remove", "tre_jammer_2_1_123456"] call tre_sys_jamming_fnc_changeJammers
 *
 * Public: No
 */

if (!isServer) exitWith { false };
params [["_sender", -1, [0]], ["_request", "", [""]], ["_id", "", [""]], ["_value", []]];

private _fromServer = _sender == SERVER_OWNER;

private _refuse = {
    WARNING_4("jammer request %1 %2 from client %3 refused: %4",_request,_id,_sender,_this);
    if (!_fromServer) then {
        [_request, _id, _this] remoteExecCall [QFUNC(requestRefused), _sender];
    };
    false
};

if (!_fromServer) then {
    private _window = GVAR(requests) getOrDefault [_sender, [-1e9, 0]];
    if (diag_tickTime - (_window select 0) > REQUEST_WINDOW) then {
        _window = [diag_tickTime, 0];
    };
    _window set [1, (_window select 1) + 1];
    GVAR(requests) set [_sender, _window];
};
if (!_fromServer && {((GVAR(requests) get _sender) select 1) > REQUEST_MAX}) exitWith {
    // Logged once per window
    if (((GVAR(requests) get _sender) select 1) == REQUEST_MAX + 1) then {
        "too many requests" call _refuse;
    };
    false
};

// IDs are made by fnc_addJammer: tre_jammer_<owner>_<number>_<number>, nothing else (they are echoed back by the
// extension and used as hash keys)
if ((_id select [0, 11]) != "tre_jammer_" || {count _id > 64} || {((_id select [11]) splitString "0123456789_") isNotEqualTo []}) exitWith {
    "bad ID" call _refuse
};

private _publish = {
    publicVariable QGVAR(globalJammers);
    GVAR(version) = GVAR(version) + 1;
};

switch (_request) do {
    case "add": {
        if (_id in GVAR(globalJammers)) exitWith { "ID already in use" call _refuse };
        if (!_fromServer && {(_id find format ["tre_jammer_%1_", _sender]) != 0}) exitWith { "ID of another machine" call _refuse };
        if (!_fromServer && {GVAR(clientJammers) == CLIENT_JAMMERS_NOBODY}) exitWith { "clients may not add jammers (server setting)" call _refuse };
        // An ID nobody owns: allowed only for the server, a logged-in admin or a Zeus
        if (!_fromServer && {GVAR(clientJammers) == CLIENT_JAMMERS_ZEUS_ADMIN} && {!([_sender, ""] call FUNC(serverMayChange))}) exitWith {
            "only a Zeus or a logged-in admin may add jammers (server setting)" call _refuse
        };
        private _owned = 0;
        {
            if (_y == _sender) then { _owned = _owned + 1; };
        } forEach GVAR(owners);
        if (!_fromServer && {_owned >= OWNED_MAX}) exitWith { (format ["owns %1 jammers already", OWNED_MAX]) call _refuse };
        ([_value] call FUNC(validateJammer)) params ["_error", "_entry"];
        if (_error != "") exitWith { _error call _refuse };

        GVAR(globalJammers) set [_id, _entry];
        GVAR(owners) set [_id, _sender];
        call _publish;
        TRACE_3("global jammer added",_id,_sender,_entry);
        true
    };
    case "state": {
        private _entry = GVAR(globalJammers) get _id;
        if (isNil "_entry") exitWith { false };
        if !(_value isEqualType true) exitWith { "on must be true or false" call _refuse };
        if !([_sender, _id] call FUNC(serverMayChange)) exitWith { "not the owner, an admin or a Zeus" call _refuse };
        if ((_entry select JAMMER_ON) isNotEqualTo _value) then {
            _entry = +_entry;
            _entry set [JAMMER_ON, _value];
            GVAR(globalJammers) set [_id, _entry];
            call _publish;
        };
        true
    };
    case "remove": {
        private _entry = GVAR(globalJammers) get _id;
        if (isNil "_entry") exitWith { false };
        if !([_sender, _id] call FUNC(serverMayChange)) exitWith { "not the owner, an admin or a Zeus" call _refuse };
        GVAR(globalJammers) deleteAt _id;
        [_id, _entry] call FUNC(serverForget);
        call _publish;
        TRACE_2("global jammer removed",_id,_sender);
        true
    };
    default { "unknown request" call _refuse };
}
