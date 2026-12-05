#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Handles ExtensionCallback events from the ACRE2Arma extension: messages from the TeamSpeak plugin
 * and loss of the pipe connection.
 *
 * Arguments:
 * 0: Extension name <STRING>
 * 1: Function ("msg" or "disconnected") <STRING>
 * 2: Data (message or disconnect reason) <STRING>
 *
 * Return Value:
 * None
 *
 * Example:
 * ["ACRE2Arma", "msg", "pong:"] call acre_sys_io_fnc_handleExtensionCallback
 *
 * Public: No
 */

params ["_name", "_function", "_data"];

if (_name != "ACRE2Arma") exitWith {};

if (_function == "msg") exitWith {
    TRACE_1("got message",_data);
    _data call CALLSTACK(GVAR(ioEventFnc));
};

if (_function == "disconnected") exitWith {
    if (GVAR(pipeCode) != "1") exitWith {};
    GVAR(hasErrored) = true;
    private _msg = "Experienced a pipe error! Closing!";
    WARNING_2("%1 (%2)",_msg,_data);
    if (isMultiplayer) then {
        [_msg] call CBA_fnc_notify;
    };
    "ACRE2Arma" callExtension ["close", []];
    GVAR(pipeCode) = "0";
    GVAR(outbox) = [];
};
