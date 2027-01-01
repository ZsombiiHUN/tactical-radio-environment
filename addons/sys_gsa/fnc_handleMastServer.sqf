#include "script_component.hpp"
/*
 * Author: TRE
 * Replaces a ground spike antenna by the one with or without a mast. Server event.
 *
 * Arguments:
 * 0: Unit that mounts or removes the mast <OBJECT>
 * 1: Ground Spike Antenna <OBJECT>
 * 2: Mount (true) or remove (false) the mast <BOOL>
 *
 * Return Value:
 * None
 *
 * Example:
 * [_unit, _gsa, true] call tre_sys_gsa_fnc_handleMastServer
 *
 * Public: No
 */

params ["_unit", "_gsa", "_mountMast"];

// Somebody else was faster. A deleted antenna can still be there for a moment
private _oldClass = ["vhf30108Item", "vhf30108spike"] select _mountMast;
if (typeOf _gsa != _oldClass || {_gsa getVariable [QGVAR(packed), false]}) exitWith {
    if (_mountMast) then {
        // The unit has already taken the mast out of its inventory
        [QGVAR(receiveItem), [_unit, "ACRE_VHF30108MAST"], _unit] call CBA_fnc_targetEvent;
    };
};
_gsa setVariable [QGVAR(packed), true];

// Disconnect the radio until the new antenna is there
private _radioId = _gsa getVariable [QGVAR(connectedRadio), ""];
private _connectedUnit = _gsa getVariable [QGVAR(connectedUnit), objNull];
if (_radioId != "") then {
    [_gsa, _connectedUnit, _radioId] call FUNC(disconnectServer);
};

private _position = getPosASL _gsa;
private _vectorDir = vectorDir _gsa;
private _vectorUp = vectorUp _gsa;
deleteVehicle _gsa;

if (!_mountMast) then {
    _position set [2, (_position select 2) + 0.168]; // The spike will sink into the ground if not
    [QGVAR(receiveItem), [_unit, "ACRE_VHF30108MAST"], _unit] call CBA_fnc_targetEvent;
};

private _newGsa = (["vhf30108spike", "vhf30108Item"] select _mountMast) createVehicle [0, 0, 0];
_newGsa setPosASL _position;
_newGsa setVectorDirAndUp [_vectorDir, _vectorUp];

if (_radioId != "") then {
    [_newGsa, _radioId, _connectedUnit] call FUNC(connectServer);
};
