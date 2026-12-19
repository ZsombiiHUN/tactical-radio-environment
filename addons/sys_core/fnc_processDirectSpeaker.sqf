#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Calculates the information required by TeamSpeak for a direct speech speaker.
 *
 * Arguments:
 * 0: Unit <OBJECT>
 *
 * Return Value:
 * Parameters to send to TeamSpeak <ARRAY>
 *
 * Example:
 * [unit] call tre_sys_core_fnc_processDirectSpeaker
 *
 * Public: No
 */

private ["_emitterPos", "_emitterDir"];
params ["_unit"];

private _id = GET_TS3ID(_unit);

private _bothSpectating = false;
private _isIntercomAttenuate = false;
private _directVolume = 1;
private _occlusion = 1; // 1 clear line of sight .. 0 fully blocked, also muffles the voice in the plugin
private _cabin = 0; // closed vehicle body between talker and listener: 0 none .. 1 maximum, cabin sound in the plugin
private _speakingType = "d";

if (_id in ACRE_SPECTATORS_LIST && {ACRE_IS_SPECTATOR}) then {
    _bothSpectating = true;
} else {
    private _attenuate = [_unit] call EFUNC(sys_attenuate,getUnitAttenuate);
    _directVolume = 1 - _attenuate;
    _cabin = _attenuate;
    _isIntercomAttenuate = [_unit] call EFUNC(sys_attenuate,isIntercomAttenuate);
};

private _listenerPos = ACRE_LISTENER_POS;
// Talker's head under the water surface (waves included, see fnc_isHeadUnderwater)
private _emitterUnderwater = false;
if (_bothSpectating || {_isIntercomAttenuate}) then {
    _emitterPos = ACRE_LISTENER_POS;
    _emitterDir = ACRE_LISTENER_DIR;
} else {
    // Hear remote Zeus
    if (_unit getVariable [QEGVAR(sys_zeus,inZeus), false]) then {
        private _zeusPosition = _unit getVariable [QEGVAR(sys_zeus,zeusPosition), [[0, 0, 0], [0, 0, 0]]];
        _emitterPos = _zeusPosition select 0;
        _emitterDir = _zeusPosition select 1;
        _emitterUnderwater = surfaceIsWater _emitterPos && {(_emitterPos select 2) < -0.2};
    } else {
        _emitterPos = AGLToASL (_unit modelToWorldVisual (_unit selectionPosition "head")); //; eyePos _unit;
        _emitterDir = eyeDirection _unit;
        _emitterUnderwater = [_unit] call FUNC(isHeadUnderwater);

        // Spectating the talker in first person (ACE or vanilla spectator): the camera sits at the talker's eyes,
        // a few centimetres in front of the "head" bone, so the plugin would place the voice behind and to the
        // side of the listener. Hear their voice from inside the head instead, like your own.
        if (
            ACRE_IS_SPECTATOR
            && {cameraOn isEqualTo vehicle _unit}
            && {(_emitterPos distance _listenerPos) < FIRST_PERSON_SPECTATE_DISTANCE}
        ) then {
            _emitterPos = _listenerPos;
            _emitterDir = ACRE_LISTENER_DIR;
        };
    };
};

private _zeusAdjustments = EGVAR(sys_zeus,zeusCommunicateViaCamera) && {call FUNC(inZeus)};
private _unitPos = getPosASL _unit;
private _zeusPos = [0, 0, 0];
private _zeusDistancePriority = false;

// Right now TRE only supports one listener pos, use the closest position while in Zeus
if (_zeusAdjustments) then {
    _speakingType = "z";
    _zeusPos = getPosASL curatorCamera;
    _zeusDistancePriority = (_zeusPos distance _emitterPos) < (_listenerPos distance _emitterPos);
    if (_zeusDistancePriority) then {
        _emitterPos = player getRelPos [_zeusPos distance2D _emitterPos, curatorCamera getRelDir _unit];
        _emitterPos set [2, (_listenerPos select 2) - ((_zeusPos select 2) - (_unitPos select 2))];
        private _azimuth = abs ((direction player) - (direction _unit));
        _emitterDir = [sin _azimuth, cos _azimuth, 0];

        // Heard at the camera, not at the Zeus player's body: only the talker's own vehicle muffles them
        if (!_bothSpectating && {!_isIntercomAttenuate}) then {
            _cabin = 0;
            if (vehicle _unit isNotEqualTo _unit && {!isTurnedOut _unit}) then {
                _cabin = ([_unit] call EFUNC(sys_attenuate,getVehicleAttenuation)) min 1;
            };
            _directVolume = 1 - _cabin;
        };
    };
};

if (ACRE_TEST_OCCLUSION && {!_bothSpectating} && {!_isIntercomAttenuate}) then {
    private _args = [_emitterPos, _listenerPos, _unit];
    if (_zeusDistancePriority) then {
        _args = [_unitPos, _zeusPos, _unit];
    };
    private _result = _args call FUNC(findOcclusion);
    _unit setVariable ["ACRE_OCCLUSION_VAL", _result];
    _directVolume = _directVolume * _result;
    _occlusion = _result;
};

private _underwater = (ACRE_LISTENER_DIVE == 1) || {_emitterUnderwater};

if (_isIntercomAttenuate) then {
    _speakingType = "i";
    _directVolume = [_unit] call EFUNC(sys_intercom,getVolumeIntercomUnit);
    _cabin = 0;
    _underwater = false;
};

// acre_sys_core_isDisabled: set by ACE (unconscious) and ACRE2 missions under the original name
if (GVAR(isDeaf) || {_unit getVariable [QGVAR(isDisabled), false]} || {_unit getVariable ["acre_sys_core_isDisabled", false]} || {_underwater}) then {
    _directVolume = 0.0;
};

private _canUnderstand = [_unit] call FUNC(canUnderstand);
private _params = [_speakingType, _id, !_canUnderstand, (_directVolume * GVAR(globalVolume))^3, _emitterPos, _emitterDir, _occlusion, _cabin];
TRACE_1("SPEAKING UPDATE",_params);
_params
