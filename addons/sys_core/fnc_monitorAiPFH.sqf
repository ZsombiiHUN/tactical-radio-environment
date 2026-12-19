#include "script_component.hpp"
/*
 * Author: ACRE2Team, TRE
 * Lets AI hear the local player talk. Every check (0.5 s) while the player speaks, each AI unit in range gets a
 * chance to hear them, based on how far the voice gets through compared to the noise around the AI:
 * - voice level at 1 m from the selected voice volume (whisper ~38 dBA ... yell ~82 dBA) and the server's
 *   "AI Voice Detection" factor (factor 2 = +6 dB, 0.5 = -6 dB)
 * - spreading and outdoor loss over the distance, terrain, walls, and closed vehicle cabins on both ends
 * - background noise at the AI: day/night, wind, rain, running engines, recent shots and explosions
 * A weak detection gives a small reveal amount (the AI only roughly knows where the voice came from).
 * Effects are local (the reveal is sent to the AI's owner).
 *
 * Arguments:
 * None
 *
 * Return Value:
 * None
 *
 * Example:
 * [] call tre_sys_core_fnc_monitorAiPFH
 *
 * Public: No
 */

private _now = time;
GVAR(aiHearingEvents) = GVAR(aiHearingEvents) select {_now - (_x select 1) <= (_x select 3)};

if (!alive acre_player) exitWith {}; // alive returns false for objNull
if (ACRE_IS_SPECTATOR) exitWith {};
if (GVAR(revealToAI) <= 0) exitWith {};
if !(acre_player in GVAR(speakers)) exitWith {};
if (isNil QEGVAR(api,selectableCurveScale)) exitWith {};
if ([acre_player] call FUNC(isHeadUnderwater)) exitWith {};

private _vehPlayer = vehicle acre_player;
private _mouth = eyePos acre_player;
private _voice = ([EGVAR(api,selectableCurveScale)] call FUNC(aiHearingVoiceLevel))
    + 20 * log GVAR(revealToAI)
    - ([acre_player] call FUNC(aiHearingCabinLoss));

// Furthest distance at which the voice could still be noticed in the quietest conditions
private _radius = (10 ^ ((_voice - AI_HEARING_NOISE_FLOOR_MIN - AI_HEARING_SNR_MIN) / 20)) min AI_HEARING_MAX_RANGE max 2;

// nearEntities doesn't return crew, so collect vehicles too and take their crew
private _units = [];
{
    if (_x isKindOf "CAManBase") then {
        _units pushBack _x;
    } else {
        if (_x isNotEqualTo _vehPlayer) then {
            _units append crew _x;
        };
    };
} forEach ((ASLToAGL _mouth) nearEntities [["CAManBase", "LandVehicle", "Air", "Ship"], _radius]);

private _candidates = [];
{
    if (!isPlayer _x && {alive _x} && {lifeState _x != "INCAPACITATED"} && {vehicle _x isNotEqualTo _vehPlayer}) then {
        private _distance = (eyePos _x) vectorDistance _mouth;
        if (_distance > 0) then { // 0 = Zeus remote control of this unit
            _candidates pushBack [_distance, _x];
        };
    };
} forEach _units;
_candidates sort true; // nearest first, they matter most if the time budget runs out

private _startTime = diag_tickTime;
{
    if (diag_tickTime - _startTime > 0.002) exitWith {};
    _x params ["_distance", "_unit"];

    private _noise = [_unit, acre_player] call FUNC(aiHearingNoise);
    private _voiceAtUnit = _voice - ([_unit] call FUNC(aiHearingCabinLoss));

    // Cheap distance-only estimate first: skip the ray casts when the AI can't hear it even in the open
    if (_voiceAtUnit - 20 * log (_distance max 1) - _noise >= AI_HEARING_SNR_MIN) then {
        private _snr = _voiceAtUnit - ([_mouth, eyePos _unit, _vehPlayer, vehicle _unit] call FUNC(aiHearingPathLoss)) - _noise;
        private _chance = 1 / (1 + exp ((AI_HEARING_SNR_MID - _snr) / AI_HEARING_SNR_SLOPE));
        TRACE_4("",_unit,_distance,_snr,_chance);

        if ((random 1) < _chance) then {
            private _amount = linearConversion [AI_HEARING_SNR_MIN, AI_HEARING_SNR_SURE, _snr, AI_HEARING_REVEAL_MIN, ACRE_REVEAL_AMOUNT, true];
            (_unit getVariable [QGVAR(lastRevealed), [-1e9, 0]]) params ["_lastTime", "_lastAmount"];

            if (_now - _lastTime > AI_HEARING_REVEAL_COOLDOWN || {_amount > _lastAmount + AI_HEARING_REVEAL_STEP}) then {
                TRACE_3("Calling reveal event",_unit,_snr,_amount);
                _unit setVariable [QGVAR(lastRevealed), [_now, _amount]];
                [QGVAR(onRevealUnit), [acre_player, _unit, _amount], _unit] call CALLSTACK(CBA_fnc_targetEvent);
            };
        };
    };
} forEach _candidates;
