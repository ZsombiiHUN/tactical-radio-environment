#include "script_component.hpp"
/*
 * Author: TRE
 * Checks the ground in front of a unit for an antenna mast: firm, not too steep and with free sky above.
 * Turns the mast so that all of its guy ropes reach the ground. People do not block it, they can step aside.
 *
 * Arguments:
 * 0: Unit <OBJECT>
 * 1: Class name of the mast <STRING>
 * 2: Position ASL to set it up from <ARRAY> (default: position of the unit)
 * 3: Direction to set it up in <NUMBER> (default: direction of the unit)
 *
 * Return Value:
 * 0: Position ASL, [] if the mast cannot stand here <ARRAY>
 * 1: Localized reason, "" if it can <STRING>
 * 2: Direction of the mast <NUMBER>
 *
 * Example:
 * [acre_player, "TRE_OE254"] call tre_sys_gsa_fnc_findMastSite
 *
 * Public: No
 */

params ["_unit", "_mastClass"];
params ["", "", ["_start", getPosASL _unit], ["_direction", getDir _unit]]; // needs _unit from the line above

private _fnc_hits = {
    params ["_from", "_to"];
    lineIntersectsSurfaces [_from, _to, _unit, GVAR(mastGhost), true, 10, "GEOM", "FIRE"] select {!((_x select 2) isKindOf "CAManBase")}
};

private _position = _start vectorAdd [MAST_DISTANCE * sin _direction, MAST_DISTANCE * cos _direction, 0];

private _hits = [_position vectorAdd [0, 0, 1.5], _position vectorAdd [0, 0, -1.5]] call _fnc_hits;
if (_hits isEqualTo []) exitWith { [[], localize LSTRING(siteUneven)] };
(_hits select 0) params ["_ground", "_normal", "_surfaceObject"];

if (_ground select 2 < 0 && {surfaceIsWater _ground}) exitWith { [[], localize LSTRING(siteWater)] };
if (_normal select 2 < MAST_MIN_NORMAL) exitWith { [[], localize LSTRING(siteUneven)] };
// A mast on something that can drive away would be left hanging in the air
if (!isNull _surfaceObject && {_surfaceObject isKindOf "AllVehicles"}) exitWith { [[], localize LSTRING(siteUneven)] };

// Straight up to the tips, and around the feed for the slanted elements
private _height = getNumber (configFile >> "CfgVehicles" >> _mastClass >> QGVAR(mastHeight));
private _foot = _ground vectorAdd [0, 0, 0.3];
private _tip = _ground vectorAdd [0, 0, _height];
private _blocked = ([_foot, _tip] call _fnc_hits) isNotEqualTo [];
if (!_blocked) then {
    private _feed = _ground vectorAdd [0, 0, _height * 0.8];
    _blocked = [[1.2, 0, 0], [-1.2, 0, 0], [0, 1.2, 0], [0, -1.2, 0]] findIf {
        ([_feed, _feed vectorAdd _x] call _fnc_hits) isNotEqualTo []
    } != -1;
};
if (_blocked) exitWith { [[], localize LSTRING(siteBlocked)] };

if ((ASLToAGL _ground) nearObjects [_mastClass, MAST_SPACING] isNotEqualTo []) exitWith { [[], localize LSTRING(siteOccupied)] };

// As the unit faces if possible. The ropes are 90 degrees apart, so further turns repeat
private _ropes = [_mastClass] call FUNC(getMastRopes);
private _turn = [0, 15, 30, 45, 60, 75] findIf {
    private _mastDirection = _direction + _x;
    _ropes findIf {
        _x params ["", "_top", "_end"];
        private _endWorld = ([_end, -_mastDirection] call BIS_fnc_rotateVector2D) vectorAdd _ground;
        lineIntersectsSurfaces [_ground vectorAdd _top, _endWorld, _unit, GVAR(mastGhost), true, 1, "GEOM", "NONE"] isEqualTo []
    } == -1
};
if (_turn == -1) exitWith { [[], localize LSTRING(siteUneven)] };

[_ground, "", _direction + 15 * _turn]
