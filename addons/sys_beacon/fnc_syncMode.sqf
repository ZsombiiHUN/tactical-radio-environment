#include "script_component.hpp"
/*
 * Author: TRE
 * Ten times a second: keeps the knob and the server together. With a position as argument the knob turns to it, and the
 * server hears of it once the knob rests. Without a change on its way the knob follows the server, which
 * switches a beacon off when it was dropped, lost or its carrier died.
 *
 * Arguments:
 * 0: Position to turn the knob to, 0 to 3, or -1 for none <NUMBER> (default: -1)
 *
 * Return Value:
 * None
 *
 * Example:
 * [1] call tre_sys_beacon_fnc_syncMode
 *
 * Public: No
 */

params [["_turnTo", -1]];
private _now = diag_tickTime;
// Called by CBA with its own arguments, a position comes as a number
if !(_turnTo isEqualType 0) then { _turnTo = -1 };
if (_turnTo < 0 && {GVAR(holdUntil) >= 0} && {_now >= GVAR(holdUntil)}) then {
    GVAR(holdUntil) = -1;
    if (!isNull findDisplay PANEL_ID && {GVAR(mode) == MODE_OFF}) then { _turnTo = MODE_2BCN };
};
if (_turnTo >= 0) exitWith {
    GVAR(mode) = _turnTo;
    GVAR(testUntil) = -1;
    GVAR(tries) = 0;
    GVAR(sendAt) = _now + 0.4;
    ["Acre_GenericClick", [0, 0, 0], [0, 0, 0], 0.6, false] call EFUNC(sys_sounds,playSound);
};

private _index = GVAR(sources) findIf {(_x select 0) == player && {_x select 3} && {_x select 4}};
private _current = if (_index < 0) then { MODE_OFF } else { GVAR(sources) select _index select 6 };
if (GVAR(sendAt) < 0 || {_current == GVAR(mode)}) exitWith {
    GVAR(mode) = _current;
    GVAR(sendAt) = -1;
};
if (_now < GVAR(sendAt)) exitWith {};
if (GVAR(tries) >= 3 || {!alive player} || {!(BEACON_ITEM in items player)}) exitWith {
    GVAR(mode) = _current;
    GVAR(sendAt) = -1;
};
GVAR(tries) = GVAR(tries) + 1;
GVAR(sendAt) = _now + 1;
if (isServer) then {
    [player, GVAR(mode)] call FUNC(requestMode);
} else {
    [player, GVAR(mode)] remoteExecCall [QFUNC(requestMode), 2];
};
