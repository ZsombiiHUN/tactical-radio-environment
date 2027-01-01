#include "script_component.hpp"
/*
 * Author: TRE
 * The status lamp of a beacon on the ground, visible at short range. Local lights
 * cost nothing for distant transmitters and disappear when a unit is recovered.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * None
 *
 * Example:
 * [] call tre_sys_beacon_fnc_lights
 *
 * Public: No
 */

if (GVAR(sources) isEqualTo [] && {GVAR(lights) isEqualTo []}) exitWith {};
private _near = [];
private _modes = [];
{
    _x params ["_source", "", "", "", "", "", "_mode"];
    if (IS_SENDING(_x) && {alive _source} && {player distance _source < 25}
        && {_source isKindOf "TRE_BeaconStation" || {_source getVariable [QGVAR(dropped), false]}}) then {
        _near pushBack _source;
        _modes pushBack _mode;
    };
} forEach GVAR(sources);
private _keep = [];
{
    _x params ["_source", "_light"];
    private _at = _near find _source;
    if (_at < 0) then {
        deleteVehicle _light;
    } else {
        _near deleteAt _at;
        _x set [2, _modes deleteAt _at];
        _keep pushBack _x;
    };
} forEach GVAR(lights);
{
    private _light = "#lightpoint" createVehicleLocal [0,0,0];
    _light setLightUseFlare true;
    _light setLightFlareSize 0.12;
    _light setLightFlareMaxDistance 20;
    _light setLightDayLight true;
    _light setLightAttenuation [0,0,4,12,0.3,1.3];
    // The lamp is on top: upright on a placed beacon, at the far end of one lying on the ground
    // The model centre of a ground holder is far above the item, so measure from its position
    private _lamp = [[0.001,0.157,0.03], [-0.001,-0.02,0.157]] select (_x isKindOf "TRE_BeaconStation");
    _light lightAttachObject [_x, (_x worldToModel (ASLToAGL (getPosASL _x))) vectorAdd _lamp];
    _keep pushBack [_x, _light, _modes select _forEachIndex];
} forEach _near;
{
    _x params ["_source", "_light", "_mode"];
    private _sky = !SENDS_406(_mode) || {GVAR(satellite) && {[_source] call FUNC(skyView)}};
    private _lamp = [_mode, diag_tickTime, _sky] call FUNC(lampState);
    _light setLightIntensity ([0, 7] select (_lamp > 0));
    if (_lamp > 0) then {
        _light setLightColor ([[0.07, 1, 0.05], [1, 0.07, 0.015]] select (_lamp - 1));
        _light setLightAmbient ([[0.01, 0.4, 0], [0.4, 0.01, 0]] select (_lamp - 1));
    };
} forEach _keep;
GVAR(lights) = _keep;
