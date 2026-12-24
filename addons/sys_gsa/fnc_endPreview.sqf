#include "script_component.hpp"
/*
 * Author: TRE
 * Ends the preview of an antenna mast.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * None
 *
 * Example:
 * call tre_sys_gsa_fnc_endPreview
 *
 * Public: No
 */

if (isNull GVAR(mastGhost)) exitWith {};

deleteVehicle GVAR(mastGhost);
GVAR(mastGhost) = objNull;
[GVAR(previewPFH)] call CBA_fnc_removePerFrameHandler;
removeMissionEventHandler ["Draw3D", GVAR(previewDraw)];
(findDisplay 46) displayRemoveEventHandler ["MouseButtonDown", GVAR(previewMouse)];
{ GVAR(previewUnit) removeAction _x } forEach GVAR(previewActions);
GVAR(previewSite) = [];
if (!isNil "ace_interaction_fnc_hideMouseHint") then { call ace_interaction_fnc_hideMouseHint; };
