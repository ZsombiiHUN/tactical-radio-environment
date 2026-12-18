#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * This function generically sets up a mission so that each side will have their own radios as well as
 * speak their own separate languages. Further API calls will be needed to allow them to speak to each
 * other, or configure specific intermingling channels.
 * This function should allow for the most basic and common TVT and gameplay setups; allowing for different
 * radios that do not interfere, as well as different languages. Call this on all clients.
 *
 * Arguments:
 * 0: Babel - true to set up a unique babel language for each side. <BOOL>
 * 1: Radio - true to set up different frequencies for each side by using different presets. <BOOL>
 *
 * Return Value:
 * None
 *
 * Example:
 * [true, true] call tre_api_fnc_setupMission;
 *
 * Public: Yes
 */

params [
    ["_setupBabel", true, [true]],
    ["_setupPresets", true, [true]]
];

if ((typeName _setupBabel) != "BOOL") exitWith { false };
if ((typeName _setupPresets) != "BOOL") exitWith { false };

if (_setupbabel) then {
    [true] call FUNC(babelSetupMission);
};

if !(_setupPresets && hasInterface) exitWith {};

[{!isNull acre_player}, {
    // Radios with side presets (CfgWeapons tre_sidePresets = 1): east default2, west default3, independent default4
    private _preset = switch (side acre_player) do {
        case east: {"default2"};
        case west: {"default3"};
        case independent: {"default4"};
        default {"default"};
    };
    {
        if (getNumber (configFile >> "CfgWeapons" >> _x >> "tre_sidePresets") == 1) then {
            [_x, _preset] call FUNC(setPreset);
        };
    } forEach (([] call EFUNC(sys_core,getAllRadios)) select 0);
}] call CBA_fnc_waitUntilAndExecute;
