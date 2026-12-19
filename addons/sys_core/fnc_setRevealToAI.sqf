#include "script_component.hpp"
/*
 * Author: ACRE2Team, TRE
 * Sets how well AI can hear players speaking (see fnc_monitorAiPFH). 1 = realistic, 2 = voices count as 6 dB
 * louder, 0.5 = 6 dB quieter, 0 = off.
 * Effects are local.
 *
 * Arguments:
 * 0: Reveal factor players to AI that speak <NUMBER>
 *
 * Return Value:
 * Reveal factor for revealing players to AI (or false on headless) <NUMBER or BOOL>
 *
 * Example:
 * _status = [0.5] call tre_sys_core_fnc_setRevealToAI
 *
 * Public: No
 */

if (!hasInterface) exitWith {false};

params [
    ["_var", 0, [0]]
];

if (_var == GVAR(revealToAI) && {GVAR(monitorAIHandle) != -1}) exitWith {_var};

GVAR(revealToAI) = _var;

if ((GVAR(revealToAI) > 0) && {GVAR(monitorAIHandle) == -1}) then {
    GVAR(monitorAIHandle) = [DFUNC(monitorAiPFH), 0.5, []] call CBA_fnc_addPerFrameHandler;

    // Shots and explosions mask voices; added once, the handler does nothing while detection is off
    if (!GVAR(aiHearingFiredAdded)) then {
        GVAR(aiHearingFiredAdded) = true;
        ["AllVehicles", "Fired", {_this call FUNC(aiHearingFired)}, true, [], true] call CBA_fnc_addClassEventHandler;
    };

    INFO("AI Detection Activated.");
};

if (GVAR(revealToAI) <= 0 && {GVAR(monitorAIHandle) != -1}) then {
    [GVAR(monitorAIHandle)] call CBA_fnc_removePerFrameHandler;
    GVAR(monitorAIHandle) = -1;
    GVAR(aiHearingEvents) = [];
    INFO("AI Detection Not Active.");
};

_var
