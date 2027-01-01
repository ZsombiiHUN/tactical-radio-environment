#include "script_component.hpp"
/*
 * Author: TRE Team
 * Ends every transmission the game still knows of. Called when the connection to the voice app is back: whatever was
 * being said when it was lost never reports its end, and would block the local radio and keep the others "speaking".
 *
 * Arguments:
 * None
 *
 * Return Value:
 * None
 *
 * Example:
 * [] call tre_sys_core_fnc_endLostTransmissions
 *
 * Public: No
 */

// Nobody whose unit we are still waiting for may start later (fnc_remoteStartSpeaking)
GVAR(pendingUnits) = createHashMap;

if (isNull acre_player) exitWith {};

// Forced release: a radio key held all the time has to be pressed again.
if (GVAR(pttKeyDown)) then {
    [] call FUNC(handleMultiPttKeyPressUp);
};
if (ACRE_LOCAL_SPEAKING) then {
    [] call FUNC(localStopSpeaking);
};

private _units = GVAR(speakers) + GVAR(keyedMicRadios);
_units pushBack acre_player;
{
    if (!isNull _x) then {
        [str (_x getVariable [QGVAR(ts3id), -1]), netId _x] call FUNC(remoteStopSpeaking);
    };
} forEach (_units arrayIntersect _units);

// Nor may a start that waits for its talker to come into range or wake up (fnc_remoteStartSpeaking) still happen
{
    _x setVariable [QGVAR(pendingStart), nil];
} forEach allPlayers;

GVAR(spectatorSpeakers) = [];
GVAR(godSpeakers) = [];
