#include "script_component.hpp"
/*
 * Author: Brett Mayson
 * Handles the speak from Zeus camera press up.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * None
 *
 * Example:
 * call tre_sys_zeus_fnc_handleZeusSpeakPressUp
 *
 * Public: No
 */

DFUNC(doHandleZeusSpeakPressUp) = {
    params ["", "_pfhID"];

    [_pfhID] call CBA_fnc_removePerFrameHandler;
    GVAR(releaseHandle) = nil;

    player setVariable [QGVAR(inZeus), false, true];

    // Stop speaking
    ["stopZeusSpeaking", ""] call EFUNC(sys_rpc,callRemoteProcedure);

    // Stop updating Zeus position
    [GVAR(speakFromZeusHandle)] call CBA_fnc_removePerFrameHandler;
    GVAR(speakFromZeusHandle) = nil;
};

// Not speaking from the camera: a stop would end whatever else is being said. Or the release is already on its way.
if (isNil QGVAR(speakFromZeusHandle) || {!isNil QGVAR(releaseHandle)}) exitWith { false };

GVAR(releaseHandle) = [DFUNC(doHandleZeusSpeakPressUp), ACRE_PTT_RELEASE_DELAY, []] call CBA_fnc_addPerFrameHandler;

false
