#include "script_component.hpp"
/*
 * Author: TRE
 * Templates of the setup window: those of TRE first, then the ones this player saved.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * Templates, each [name, setup (fnc_readSetup), own] <ARRAY>
 *
 * Example:
 * [] call tre_sys_radiosetup_fnc_templates
 *
 * Public: No
 */

private _own = profileNamespace getVariable [TEMPLATES_KEY, []];
if !(_own isEqualType []) then {_own = []};
[
    [LLSTRING(template_squad), [[
        ["ACRE_PRC343", [1, 1], WHO_ALL, EAR_KEEP, "", true]
    ], MODE_GIVE, false, true, true], false],
    [LLSTRING(template_command), [[
        ["ACRE_PRC343", [1, 1], WHO_ALL, EAR_LEFT, "", true],
        ["ACRE_PRC152", 1, WHO_LEADERS, EAR_RIGHT, "COMMAND", false]
    ], MODE_GIVE, false, true, true], false],
    [LLSTRING(template_dual), [[
        ["ACRE_PRC343", [1, 1], WHO_MEMBERS, EAR_KEEP, "", true],
        ["ACRE_PRC163", [2, 1], WHO_LEADERS, EAR_SPLIT, "", true]
    ], MODE_GIVE, false, true, true], false]
] + ((_own select {_x isEqualType [] && {_x isEqualTypeArray ["", []]}}) apply {_x + [true]})
