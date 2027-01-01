#include "script_component.hpp"
/*
 * Author: TRE
 * Switches the carried DF-2 on or off.
 *
 * Arguments:
 * 0: Frequency to switch it on with, 30 to 512 MHz <NUMBER> (default: 243)
 *
 * Return Value:
 * Done <BOOL>
 *
 * Example:
 * [121.5] call tre_sys_beacon_fnc_toggleReceiver
 *
 * Public: No
 */

if (!hasInterface) exitWith {false};
if (GVAR(receiverActive)) exitWith {
    GVAR(receiverActive) = false;
    GVAR(receiver) = objNull;
    GVAR(links) = [];
    DF_LAYER cutText ["", "PLAIN"];
    true
};

params [["_frequency", GUARD_MHZ, [0]]];
if (!alive player || {ACRE_IS_SPECTATOR} || {IS_MUTED(player)} || {!(RECEIVER_ITEM in items player)}
    || {!finite _frequency} || {_frequency < 30 || {_frequency > 512}}) exitWith {false};

GVAR(receiverActive) = true;
GVAR(receiver) = player;
GVAR(frequency) = _frequency;
GVAR(peak) = 0;
GVAR(nextPulse) = 0;
if (isNull (findDisplay PANEL_ID)) then {
    DF_LAYER cutRsc [QGVAR(meter), "PLAIN", 0, false];
};
true
