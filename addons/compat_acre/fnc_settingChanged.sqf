#include "script_component.hpp"
/*
 * Author: TRE
 * Keeps the ACRE2 name of a TRE CBA setting in step with it (tre_sys_gestures_enabled -> acre_sys_gestures_enabled),
 * because mods written for ACRE2 read those variables. Also fixes the radio models of TSP Animate - Radio when its
 * radio library setting changes. Called by the CBA_SettingChanged event, which CBA raises for every setting at init and on change.
 *
 * Arguments:
 * 0: Setting name <STRING>
 * 1: Setting value <ANY>
 *
 * Return Value:
 * None
 *
 * Example:
 * ["tre_sys_gestures_enabled", true] call tre_compat_acre_fnc_settingChanged
 *
 * Public: No
 */

params ["_setting", "_value"];

if (_setting select [0, 4] == "tre_") exitWith {
    if (_setting == QEGVAR(sys_gestures,enabled)) then {
        // TRE's own radio gestures only play with ACE loaded (as in ACRE2). Other animation mods (WBK) step aside
        // while this reads true, so only report it as on when the gestures really play.
        _value = _value && {isClass (configFile >> "CfgPatches" >> "ace_common")};
    };
    missionNamespace setVariable ["acre_" + (_setting select [4]), _value];
};

if (_setting == "tsp_animate_radio_library") then {
    call FUNC(fixAnimateRadioModels);
};
