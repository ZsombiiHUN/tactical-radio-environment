#include "script_component.hpp"

if (!hasInterface) exitWith {};

// Virtual Arsenal (BIS_fnc_arsenal): radio stats as tooltips of the radios in its item lists. The ACE Arsenal shows them
// as stats (ace_arsenal_stats.hpp).
[missionNamespace, "arsenalOpened", {
    params ["_display"];

    if (GVAR(vanillaTooltipHandle) >= 0) then {
        [GVAR(vanillaTooltipHandle)] call CBA_fnc_removePerFrameHandler;
    };
    GVAR(vanillaTooltipHandle) = [FUNC(vanillaArsenalTooltips), VANILLA_TOOLTIP_INTERVAL, [_display]] call CBA_fnc_addPerFrameHandler;
}] call BIS_fnc_addScriptedEventHandler;

[missionNamespace, "arsenalClosed", {
    if (GVAR(vanillaTooltipHandle) >= 0) then {
        [GVAR(vanillaTooltipHandle)] call CBA_fnc_removePerFrameHandler;
        GVAR(vanillaTooltipHandle) = -1;
    };
}] call BIS_fnc_addScriptedEventHandler;
