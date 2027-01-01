#include "script_component.hpp"
// A shielded, short-range status flash on the physical beacon. Local lights
// cost nothing for distant transmitters and disappear when a unit is recovered.
if (GVAR(sources) isEqualTo [] && {GVAR(lights) isEqualTo []}) exitWith {};
private _near = [];
{
    _x params ["_source", "", "", "_on"];
    if (_on && {alive _source} && {player distance _source < 25}
        && {_source isKindOf "TRE_BeaconStation" || {_source getVariable [QGVAR(dropped), false]}}) then {
        _near pushBack _source;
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
        _keep pushBack _x;
    };
} forEach GVAR(lights);
{
    private _light = "#lightpoint" createVehicleLocal [0,0,0];
    _light setLightColor [1,0.07,0.015];
    _light setLightAmbient [0.4,0.01,0];
    _light setLightUseFlare true;
    _light setLightFlareSize 0.12;
    _light setLightFlareMaxDistance 20;
    _light setLightDayLight true;
    _light setLightAttenuation [0,0,4,12,0.3,1.3];
    // The lamp is on top: upright on a placed beacon, at the far end of one lying on the ground
    // The model centre of a ground holder is far above the item, so measure from its position
    private _lamp = [[0.002,0.162,0.03], [-0.002,-0.02,0.162]] select (_x isKindOf "TRE_BeaconStation");
    _light lightAttachObject [_x, (_x worldToModel (ASLToAGL (getPosASL _x))) vectorAdd _lamp];
    _keep pushBack [_x, _light];
} forEach _near;
{(_x select 1) setLightIntensity ([0, 7] select ((diag_tickTime mod 1.5) < 0.35))} forEach _keep;
GVAR(lights) = _keep;
