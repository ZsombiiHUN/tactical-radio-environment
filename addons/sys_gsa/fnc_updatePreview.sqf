#include "script_component.hpp"
/*
 * Author: TRE
 * Moves the preview of an antenna mast to where its unit would set it up, and checks that spot. Per-frame handler.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * None
 *
 * Example:
 * call tre_sys_gsa_fnc_updatePreview
 *
 * Public: No
 */

private _unit = GVAR(previewUnit);
if (_unit != acre_player || {!([_unit] call FUNC(canDeployMast))}) exitWith { call FUNC(endPreview); };

private _mastClass = GVAR(previewClass);
private _start = getPosASL _unit;
private _facing = getDir _unit;
([_unit, _mastClass, _start, _facing] call FUNC(findMastSite)) params ["_position", "_reason", ["_direction", _facing]];

private _circle = [];
private _text = _reason;
if (_reason == "") then {
    GVAR(previewSearch) set [2, []];
    private _time = [_unit] call FUNC(mastWorkTime);
    _text = format [localize ([LSTRING(previewReady), LSTRING(previewReadyHelp)] select (_time < GVAR(mastSetupTime))), round _time];

    // How far a radio can be from the mast
    private _length = getNumber (configFile >> "CfgVehicles" >> _mastClass >> QGVAR(cableLength));
    for "_angle" from 0 to 360 step 10 do {
        private _point = _position vectorAdd [_length * sin _angle, _length * cos _angle, 0];
        _point set [2, (getTerrainHeightASL _point) + 0.15];
        _circle pushBack _point;
    };
} else {
    _position = _start vectorAdd [MAST_DISTANCE * sin _facing, MAST_DISTANCE * cos _facing, 0];
    _position set [2, getTerrainHeightASL _position];

    // Look for the nearest free spot, a few places at a time. Start again when the unit has moved.
    GVAR(previewSearch) params ["_origin", "_next", "_spot"];
    if (_origin distance2D _start > 1) then {
        _origin = _start;
        _next = 0;
        _spot = [];
    };
    for "_i" from _next to ((_next + 1) min (PREVIEW_SPOTS - 1)) do {
        if (_spot isNotEqualTo []) exitWith {};
        private _distance = 2 * (1 + floor (_i / 8));
        private _angle = _facing + 45 * (_i mod 8);
        private _from = _origin vectorAdd [_distance * sin _angle, _distance * cos _angle, 0];
        _from set [2, getTerrainHeightASL _from];
        _spot = ([_unit, _mastClass, _from, _facing] call FUNC(findMastSite)) select 0;
    };
    GVAR(previewSearch) = [_origin, (_next + 2) min PREVIEW_SPOTS, _spot];
};

GVAR(mastGhost) setDir _direction;
GVAR(mastGhost) setVectorUp [0, 0, 1];
GVAR(mastGhost) setPosWorld _position;

// Each rope down to the ground, or to its lowest end where it does not reach it
private _ropes = ([_mastClass] call FUNC(getMastRopes)) apply {
    _x params ["", "_top", "_end"];
    private _from = _position vectorAdd _top;
    private _to = _position vectorAdd ([_end, -_direction] call BIS_fnc_rotateVector2D);
    private _hits = lineIntersectsSurfaces [_from, _to, _unit, GVAR(mastGhost), true, 1, "GEOM", "NONE"];
    [_from, if (_hits isEqualTo []) then { _to } else { (_hits select 0) select 0 }]
};

GVAR(previewSite) = [_position, _reason, _ropes, _text, _circle];
