#include "script_component.hpp"
/*
 * Author: Brett Mayson
 * Handles the speak from Zeus camera press down.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * None
 *
 * Example:
 * call tre_sys_zeus_fnc_handleZeusSpeakPress
 *
 * Public: No
 */


if (ACRE_IS_SPECTATOR) exitWith {
    [LSTRING(NoCameraSpeakInSpectator)] call FUNC(showMessage);
    false
};

// Dead players cannot talk from the camera. An unconscious body is fine: the voice comes from the camera, and
// isMuted does not mute a unit while its inZeus flag is set.
if (([acre_player] call EFUNC(sys_core,getAlive)) != 1) exitWith { false };

if (call EFUNC(sys_core,inZeus) && {GVAR(zeusCommunicateViaCamera)}) then {
    // Pressed again before the release was sent: keep speaking
    if (!isNil QGVAR(releaseHandle)) then {
        [GVAR(releaseHandle)] call CBA_fnc_removePerFrameHandler;
        GVAR(releaseHandle) = nil;
    };
    if (!isNil QGVAR(speakFromZeusHandle)) exitWith {};

    GVAR(keyDownWait) = true;
    player setVariable [QGVAR(inZeus), true, true];

    // Start speaking
    ["startZeusSpeaking", ""] call EFUNC(sys_rpc,callRemoteProcedure);

    // Update Zeus position
    GVAR(speakFromZeusHandle) = [{
        player setVariable [QGVAR(zeusPosition),
            [getPosASL curatorCamera, getCameraViewDirection curatorCamera],
        true];
    }, ZEUS_POSITION_FREQUENCY] call CBA_fnc_addPerFrameHandler;
};

false
