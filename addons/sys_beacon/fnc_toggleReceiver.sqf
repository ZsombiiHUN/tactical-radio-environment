#include "script_component.hpp"
// With no argument, toggle the carried receiver on guard.
// Mission scripts can choose another frequency, e.g. [121.5] call tre_sys_beacon_fnc_toggleReceiver.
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
