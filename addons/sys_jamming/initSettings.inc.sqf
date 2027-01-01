// Server settings: forced the same for everyone (jamming is computed on each listener's machine)

[
    QGVAR(enabled),
    "CHECKBOX",
    [localize LSTRING(enabled_displayName), localize LSTRING(enabled_description)],
    ["TRE", localize LSTRING(category)],
    true,
    true,
    {GVAR(version) = GVAR(version) + 1}
] call CBA_fnc_addSetting;

[
    QGVAR(strength),
    "SLIDER",
    [localize LSTRING(strength_displayName), localize LSTRING(strength_description)],
    ["TRE", localize LSTRING(category)],
    [0.1, 10, 1, 1],
    true,
    {GVAR(version) = GVAR(version) + 1}
] call CBA_fnc_addSetting;

[
    QGVAR(cutoff),
    "SLIDER",
    [localize LSTRING(cutoff_displayName), localize LSTRING(cutoff_description)],
    ["TRE", localize LSTRING(category)],
    [500, 20000, 5000, 0],
    true,
    {GVAR(version) = GVAR(version) + 1}
] call CBA_fnc_addSetting;

[
    QGVAR(affectOwnSide),
    "CHECKBOX",
    [localize LSTRING(affectOwnSide_displayName), localize LSTRING(affectOwnSide_description)],
    ["TRE", localize LSTRING(category)],
    false,
    true,
    {GVAR(version) = GVAR(version) + 1}
] call CBA_fnc_addSetting;

[
    QGVAR(rangeHandheld),
    "SLIDER",
    [localize LSTRING(rangeHandheld_displayName), localize LSTRING(range_description)],
    ["TRE", localize LSTRING(category)],
    [0.25, 4, 1, 2],
    true
] call CBA_fnc_addSetting;

[
    QGVAR(rangeManpack),
    "SLIDER",
    [localize LSTRING(rangeManpack_displayName), localize LSTRING(range_description)],
    ["TRE", localize LSTRING(category)],
    [0.25, 4, 1, 2],
    true
] call CBA_fnc_addSetting;

[
    QGVAR(rangeVehicle),
    "SLIDER",
    [localize LSTRING(rangeVehicle_displayName), localize LSTRING(range_description)],
    ["TRE", localize LSTRING(category)],
    [0.25, 4, 1, 2],
    true
] call CBA_fnc_addSetting;

[
    QGVAR(clientJammers),
    "LIST",
    [localize LSTRING(clientJammers_displayName), localize LSTRING(clientJammers_description)],
    ["TRE", localize LSTRING(category)],
    [[CLIENT_JAMMERS_ANYONE, CLIENT_JAMMERS_ZEUS_ADMIN, CLIENT_JAMMERS_NOBODY], [LSTRING(clientJammers_anyone), LSTRING(clientJammers_zeusAdmin), LSTRING(clientJammers_nobody)], 0],
    true
] call CBA_fnc_addSetting;

// Bands of the RJ-1's five presets, "lowest-highest" in MHz (fnc_soldierBand)
{
    [
        format ["%1%2", QGVAR(soldierPreset), _forEachIndex + 1],
        "EDITBOX",
        [format [localize LSTRING(soldier_preset), _forEachIndex + 1], localize LSTRING(soldier_presetHint)],
        ["TRE", localize LSTRING(category)],
        _x,
        true
    ] call CBA_fnc_addSetting;
} forEach ["30-88", "118-174", "225-400", "400-512", "30-512"];
