#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Updates the position, viewing direction and surroundings of the local player.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * None
 *
 * Example:
 * [] call tre_sys_core_fnc_updateSelf
 *
 * Public: No
 */

// ref bug: http://feedback.arma3.com/view.php?id=15580
private _projectPos = AGLToASL positionCameraToWorld [0, 0, 0];

if (EGVAR(sys_zeus,zeusCommunicateViaCamera) && FUNC(inZeus)) then {
    ACRE_LISTENER_DIR = eyeDirection player;
} else {
    ACRE_LISTENER_DIR = (AGLToASL positionCameraToWorld [0, 0, 1]) vectorDiff _projectPos;
};

if (ACRE_IS_SPECTATOR) then {
    ACRE_LISTENER_POS = _projectPos;
} else {
    ACRE_LISTENER_POS = acre_player modelToWorldVisualWorld (acre_player selectionPosition "pilot");
};

// Head under the water surface (waves included), not merely below sea level: a swimmer's head dips below 0 m ASL
// with the waves, and some land lies below sea level
private _dive = if (ACRE_IS_SPECTATOR) then {
    surfaceIsWater ACRE_LISTENER_POS && {(ACRE_LISTENER_POS select 2) < -0.2}
} else {
    [acre_player] call FUNC(isHeadUnderwater)
};
ACRE_LISTENER_DIVE = [0, 1] select _dive;

private _additionalValues = [[] call FUNC(getSpeakingLanguageId)];
private _updateSelf = [];
_updateSelf append ACRE_LISTENER_POS;
_updateSelf append ACRE_LISTENER_DIR;
_updateSelf append _additionalValues;
_updateSelf append ([ACRE_LISTENER_POS] call FUNC(getSurroundings));

["updateSelf", _updateSelf] call EFUNC(sys_rpc,callRemoteProcedure);
