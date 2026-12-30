#include "script_component.hpp"
/*
 * Author: TRE contributors
 * Checks the running transmission that waited longest, at most one per frame, so the cost of a frame stays the same
 * however many players transmit. Removes itself when nobody transmits.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * None
 *
 * Example:
 * [] call tre_sys_report_fnc_update
 *
 * Public: No
 */

if (GVAR(queue) isEqualTo []) exitWith {
    [GVAR(handle)] call CBA_fnc_removePerFrameHandler;
    GVAR(handle) = -1;
    GVAR(receiversTime) = -RECEIVERS_MAX_AGE; // settings may change until the next transmission
};

private _key = GVAR(queue) select 0;
private _running = GVAR(active) get _key;
_running params ["_unit", "_entry", "_next"];
private _now = diag_tickTime;
if (_now < _next) exitWith {};

if (isNull _unit || {_now - (_entry select ENTRY_START) > MAX_DURATION}) exitWith {
    GVAR(queue) deleteAt 0;
    GVAR(active) deleteAt _key;
};

private _listen = (_entry select ENTRY_KIND) == "FROM";

// Reading the player's radios takes a frame of its own
if (_listen && {_now - GVAR(receiversTime) >= RECEIVERS_MAX_AGE}) exitWith {
    [] call FUNC(updateReceivers);
};

// Back in the queue first: an error in the check must not hold up the others
_running set [2, _now + CHECK_INTERVAL];
GVAR(queue) deleteAt 0;
GVAR(queue) pushBack _key;

if (_listen) then {
    [_unit, _entry] call FUNC(checkTransmission);
};
