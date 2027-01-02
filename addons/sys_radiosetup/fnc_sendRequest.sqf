#include "script_component.hpp"
/*
 * Author: TRE
 * Sends a request of this Zeus to the server (fnc_serverRequest).
 *
 * Arguments:
 * 0: "setup", "forget", "check", "presets" or "vehicle" <STRING>
 * 1: Values of the request <ARRAY>
 *
 * Return Value:
 * None
 *
 * Example:
 * ["check", [_unit]] call tre_sys_radiosetup_fnc_sendRequest
 *
 * Public: No
 */

if (isServer) then {
    _this call FUNC(serverRequest);
} else {
    _this remoteExecCall [QFUNC(serverRequest), SERVER_OWNER];
};
nil
