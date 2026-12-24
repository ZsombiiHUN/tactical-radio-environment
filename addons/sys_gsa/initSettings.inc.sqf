[
    QGVAR(mastSetupTime),
    "SLIDER",
    [localize LSTRING(mastSetupTime_displayName), localize LSTRING(mastSetupTime_description)],
    ["TRE", localize LSTRING(category)],
    [5, 900, 60, 0],
    true
] call CBA_fnc_addSetting;
