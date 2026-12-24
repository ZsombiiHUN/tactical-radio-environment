#include "script_component.hpp"
/*
 * Author: TRE
 * Starts to set up the antenna mast where its preview stands. Does nothing on a spot where it cannot stand.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * Started <BOOL>
 *
 * Example:
 * call tre_sys_gsa_fnc_confirmPreview
 *
 * Public: No
 */

// The click that chose the menu entry must not confirm at once
if (isNull GVAR(mastGhost) || {diag_tickTime - GVAR(previewStart) < 0.4}) exitWith { false };
if ((GVAR(previewSite) param [1, "-"]) != "") exitWith { false }; // the reason is on the screen

call FUNC(endPreview);
// The mast of the preview is gone in the next frame
[{ _this call FUNC(deployMast) }, [GVAR(previewUnit)]] call CBA_fnc_execNextFrame;
true
