#include "script_component.hpp"
/*
 * Author: TRE
 * Shows where the antenna mast a unit wears would stand, before the work starts. The mast follows the unit. Green: it
 * can stand there, with the time it takes and a circle as wide as the cable is long. Red: it cannot, with the reason
 * and the nearest free spot. Only this player sees it.
 *
 * Arguments:
 * 0: Unit, local <OBJECT>
 *
 * Return Value:
 * Started <BOOL>
 *
 * Example:
 * [acre_player] call tre_sys_gsa_fnc_previewMast
 *
 * Public: No
 */

params ["_unit"];

if (!isNull GVAR(mastGhost) || {!([_unit] call FUNC(canDeployMast))}) exitWith { false };

GVAR(previewClass) = [_unit] call FUNC(getPackedMast);
private _model = getText (configFile >> "CfgVehicles" >> GVAR(previewClass) >> "model");
// Simple objects are created from a path without the leading backslash
if (_model select [0, 1] == "\") then { _model = _model select [1]; };
GVAR(mastGhost) = createSimpleObject [_model, getPosASL _unit, true];
_unit disableCollisionWith GVAR(mastGhost);

GVAR(previewUnit) = _unit;
GVAR(previewSite) = [];
GVAR(previewSearch) = [[0, 0, 0], 0, []];
GVAR(previewStart) = diag_tickTime;

GVAR(previewActions) = [
    _unit addAction [
        format ["<t color='#80ff80'>%1</t>", localize LSTRING(previewConfirm)],
        { call FUNC(confirmPreview) },
        nil, 20, true, false, "DefaultAction", "_this == _target"
    ],
    _unit addAction [localize LSTRING(previewCancel), { call FUNC(endPreview) }, nil, 19, false, true, "", "_this == _target"]
];
GVAR(previewMouse) = (findDisplay 46) displayAddEventHandler ["MouseButtonDown", {
    params ["", "_button"];
    if (_button == 1) then { call FUNC(endPreview); };
    false
}];
if (!isNil "ace_interaction_fnc_showMouseHint") then {
    [localize LSTRING(previewConfirm), localize LSTRING(previewCancel)] call ace_interaction_fnc_showMouseHint;
};

GVAR(previewPFH) = [LINKFUNC(updatePreview), 0.05] call CBA_fnc_addPerFrameHandler;
GVAR(previewDraw) = addMissionEventHandler ["Draw3D", { call FUNC(drawPreview) }];

true
