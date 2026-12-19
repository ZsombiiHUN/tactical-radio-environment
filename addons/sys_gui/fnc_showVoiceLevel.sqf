#include "script_component.hpp"
/*
 * Author: TRE
 * Shows the voice level display (icon, five stepped bars and the level name) and fills it in.
 * Children are laid out from the group size, in design units of a 236 x 52 px panel,
 * so the display follows any size set in the layout editor.
 *
 * Arguments:
 * 0: Volume Level (0..1) <NUMBER>
 * 1: Duration <NUMBER> (default: 0)
 *    -1: only update an open display, 0: open until closed, >0: open, then fade out after this many seconds
 *
 * Return Value:
 * None
 *
 * Example:
 * [0.75, 1.5] call tre_sys_gui_fnc_showVoiceLevel
 *
 * Public: No
 */

params ["_volumeLevel", ["_duration", 0]];

if (_duration >= 0) then {
    VOLUME_CONTROL_LAYER cutRsc [QGVAR(VolumeControl), "PLAIN", 0, false];
    GVAR(voiceLevelFlashId) = GVAR(voiceLevelFlashId) + 1;
};

private _group = uiNamespace getVariable [QGVAR(voiceLevelDisplay), controlNull];
if (isNull _group) exitWith {};

(ctrlPosition _group) params ["", "", "_w", "_h"];
private _kx = _w / 236;
private _ky = _h / 52;

private _step = 0 max round (_volumeLevel / VOLUME_LEVEL_CHANGE) min (VOLUME_LEVEL_STEPS - 1);
private _color = +(_volumeLevel call FUNC(getVolumeColor));
_color set [3, 0.94];

private _ctrl = _group controlsGroupCtrl IDC_VOICE_LEVEL_BACKGROUND;
_ctrl ctrlSetPosition [0, 0, _w, _h];
_ctrl ctrlCommit 0;

_ctrl = _group controlsGroupCtrl IDC_VOICE_LEVEL_ICON;
_ctrl ctrlSetPosition [12 * _kx, 6 * _ky, 40 * _kx, 40 * _ky];
_ctrl ctrlCommit 0;

// Bars snap to whole screen pixels: one shared baseline and the same width for every bar,
// otherwise separate rounding of each bar's top and height leaves single bars a pixel off.
(ctrlPosition _group) params ["_groupX", "_groupY"];
private _snapX = {(round ((_groupX + _this) / pixelW)) * pixelW - _groupX};
private _snapY = {(round ((_groupY + _this) / pixelH)) * pixelH - _groupY};
private _baseline = (39 * _ky) call _snapY;
private _barWidth = (1 max round (7 * _kx / pixelW)) * pixelW;
for "_i" from 0 to (VOLUME_LEVEL_STEPS - 1) do {
    private _barTop = (39 * _ky - 26 * (0.36 + 0.16 * _i) * _ky) call _snapY;
    _ctrl = _group controlsGroupCtrl (IDC_VOICE_LEVEL_BAR + _i);
    _ctrl ctrlSetPosition [((62 + 10 * _i) * _kx) call _snapX, _barTop, _barWidth, _baseline - _barTop];
    _ctrl ctrlSetBackgroundColor ([[1, 1, 1, 0.22], _color] select (_i <= _step));
    _ctrl ctrlCommit 0;
};

private _fontHeight = 25 * _ky;
_ctrl = _group controlsGroupCtrl IDC_VOICE_LEVEL_NAME;
_ctrl ctrlSetPosition [115 * _kx, (_h - _fontHeight) / 2, 117 * _kx, _fontHeight];
_ctrl ctrlSetFontHeight _fontHeight;
_ctrl ctrlSetText toUpper localize ([
    LSTRING(VoiceLevelWhisper),
    LSTRING(VoiceLevelQuiet),
    LSTRING(VoiceLevelNormal),
    LSTRING(VoiceLevelLoud),
    LSTRING(VoiceLevelShout)
] select _step);
_ctrl ctrlCommit 0;

if (_duration > 0) then {
    [{
        params ["_flashId"];
        if (_flashId == GVAR(voiceLevelFlashId) && {!GVAR(volumeOpen)}) then {
            VOLUME_CONTROL_LAYER cutFadeOut 0.3;
        };
    }, [GVAR(voiceLevelFlashId)], _duration] call CBA_fnc_waitAndExecute;
};
