#include "script_component.hpp"
/*
 * Makes ACRE2 function names work with TRE: every tre_*_fnc_* function is also available as acre_*_fnc_*
 * (acre_api_fnc_getCurrentRadio -> tre_api_fnc_getCurrentRadio), so missions and mods written for ACRE2 keep working.
 * Runs after all other TRE components (see requiredAddons), so their functions exist already.
 */

ADDON = false;

PREP_RECOMPILE_START;
#include "XEH_PREP.hpp"
PREP_RECOMPILE_END;

// ACRE2 itself replaces our acre_* addon aliases when both mods are loaded
if (!isNumber (configFile >> "CfgPatches" >> "acre_main" >> "treAlias")) then {
    ERROR_WITH_TITLE("TRE","ACRE2 and TRE are both loaded. Load only one of them.");
};

private _count = 0;
{
    if (_x select [0, 4] == "tre_" && {"_fnc_" in _x}) then {
        private _alias = "acre_" + (_x select [4]);
        if (isNil _alias) then {
            missionNamespace setVariable [_alias, missionNamespace getVariable _x];
            _count = _count + 1;
        };
    };
} forEach allVariables missionNamespace;
INFO_1("%1 ACRE2 function names linked to TRE",_count);

// ACRE2 setting names (acre_sys_gestures_enabled, ...) for mods that read them; not when ACRE2 itself is loaded
if (isNumber (configFile >> "CfgPatches" >> "acre_main" >> "treAlias")) then {
    ["CBA_SettingChanged", LINKFUNC(settingChanged)] call CBA_fnc_addEventHandler;
};

ADDON = true;
