[
    QGVAR(postmixGlobalVolume),
    "SLIDER",
    localize LSTRING(postmixGlobalVolume_displayName),
    "TRE",
    [0, 3, 1, 2],
    false,
    {["globalVolume", _this] call FUNC(setPluginSetting)}
] call CBA_fnc_addSetting;

[
    QGVAR(premixGlobalVolume),
    "SLIDER",
    localize LSTRING(premixGlobalVolume_displayName),
    "TRE",
    [0, 3, 1, 2],
    false,
    {["premixGlobalVolume", _this] call FUNC(setPluginSetting)}
] call CBA_fnc_addSetting;

[
    QGVAR(defaultRadioVolume),
    "LIST",
    localize LSTRING(defaultRadioVolume_displayName),
    "TRE",
    [[0.2, 0.4, 0.6, 0.8, 1], ["20%", "40%", "60%", "80%", "100%"], 3]
] call CBA_fnc_addSetting;

[
    QGVAR(spectatorVolume),
    "SLIDER",
    localize LSTRING(spectatorVolume_displayName),
    "TRE",
    [0, 1, 1, 2],
    false,
    {}
] call CBA_fnc_addSetting;

[
    QGVAR(godVolume),
    "SLIDER",
    localize LSTRING(godVolume_displayName),
    "TRE",
    [0.2, 1, 1, 2], // Minimal value so it always stays hearable
    false,
    {}
] call CBA_fnc_addSetting;

[
    QGVAR(radioNoise),
    "CHECKBOX",
    localize LSTRING(radioNoise_displayName),
    "TRE",
    true,
    false,
    {["disableRadioNoise", _this] call FUNC(setPluginSetting)}
] call CBA_fnc_addSetting;

[
    QGVAR(enhancedAudio),
    "CHECKBOX",
    [localize LSTRING(enhancedAudio_displayName), localize LSTRING(enhancedAudio_description)],
    "TRE",
    true,
    false,
    {["disableEnhancedAudio", _this] call FUNC(setPluginSetting)}
] call CBA_fnc_addSetting;

[
    QGVAR(hrtf),
    "CHECKBOX",
    [localize LSTRING(hrtf_displayName), localize LSTRING(hrtf_description)],
    "TRE",
    true,
    false,
    {["disableHrtf", _this] call FUNC(setPluginSetting)}
] call CBA_fnc_addSetting;

[
    QGVAR(unmuteClients),
    "CHECKBOX",
    localize LSTRING(unmuteClients_displayName),
    "TRE",
    true,
    false,
    {["disableUnmuteClients", _this] call FUNC(setPluginSetting)}
] call CBA_fnc_addSetting;

// Teamspeak Channel Switching
// Switch channels
[
    QGVAR(ts3ChannelSwitch),
    "CHECKBOX",
    localize LSTRING(ts3ChannelSwitch_displayName),
    "TRE",
    true,
    false,
    {["disableTS3ChannelSwitch", _this] call FUNC(setPluginSetting)}
] call CBA_fnc_addSetting;

// Channel Name
[
    QGVAR(ts3ChannelName),
    "EDITBOX",
    localize LSTRING(ts3ChannelName_displayName),
    "TRE",
    "",
    true,
    {if (!isNull (findDisplay 46)) then {call EFUNC(sys_io,ts3ChannelMove)};}
] call CBA_fnc_addSetting;

// Channel Password
[
    QGVAR(ts3ChannelPassword),
    "EDITBOX",
    localize LSTRING(ts3ChannelPassword_displayName),
    "TRE",
    ["", true],
    true,
    {if (!isNull (findDisplay 46)) then {call EFUNC(sys_io,ts3ChannelMove)};}
] call CBA_fnc_addSetting;

// Difficulty settings
// Interference
[
    QGVAR(interference),
    "CHECKBOX",
    localize LSTRING(interference_displayName),
    "TRE",
    true,
    true,
    {[_this] call FUNC(setInterference)}
] call CBA_fnc_addSetting;

// Full duplex
[
    QGVAR(fullDuplex),
    "CHECKBOX",
    localize LSTRING(fullDuplex_displayName),
    "TRE",
    false,
    true
] call CBA_fnc_addSetting;

// Antena direction
[
    QGVAR(ignoreAntennaDirection),
    "CHECKBOX",
    localize LSTRING(antennaDirection_displayName),
    "TRE",
    false,
    true,
    {[_this] call FUNC(ignoreAntennaDirection)}
] call CBA_fnc_addSetting;

// Antena direction
[
    QGVAR(automaticAntennaDirection),
    "CHECKBOX",
    localize LSTRING(autoAntennaDirection_displayName),
    "TRE",
    false
] call CBA_fnc_addSetting;

// Terrain loss
[
    QGVAR(terrainLoss),
    "SLIDER",
    localize LSTRING(terrainLoss_displayName),
    "TRE",
    [0, 1, 1, 2],
    true,
    {[_this] call FUNC(setLossModelScale)}
] call CBA_fnc_addSetting;

// Reveal to AI
[
    QGVAR(revealToAI),
    "SLIDER",
    [localize LSTRING(revealToAI_displayName), localize LSTRING(revealToAI_description)],
    "TRE",
    [0, 2.50, 1, 2],
    true,
    {[_this] call FUNC(setRevealToAI)}
] call CBA_fnc_addSetting;

// Notification Settings - not yet implemented
/*[
    QGVAR(incomingTransmissionNotification),
    "CHECKBOX",
    localize LSTRING(incomingTransmissionNotification),
    "TRE",
    false,
    true,
    {}
] call CBA_fnc_addSetting;

[
    QGVAR(rackTransmissionNotification),
    "CHECKBOX",
    localize LSTRING(rackTransmissionNotification),
    "TRE",
    false,
    true,
    {}
] call CBA_fnc_addSetting;*/

[
    QGVAR(unconsciousMute),
    "CHECKBOX",
    [localize LSTRING(unconsciousMute_displayName), localize LSTRING(unconsciousMute_description)],
    "TRE",
    true,
    true, // Global: forced the same for everyone, set by the server/mission
    {}
] call CBA_fnc_addSetting;

[
    QGVAR(radioBackground),
    "CHECKBOX",
    [localize LSTRING(radioBackground_displayName), localize LSTRING(radioBackground_description)],
    "TRE",
    true,
    true, // Global: forced the same for everyone, set by the server/mission
    {}
] call CBA_fnc_addSetting;

[
    QGVAR(radioBackgroundLevel),
    "SLIDER",
    [localize LSTRING(radioBackgroundLevel_displayName), localize LSTRING(radioBackgroundLevel_description)],
    "TRE",
    [0.1, 1, 0.5, 2],
    true, // Global: every player's background goes out equally loud
    {}
] call CBA_fnc_addSetting;

[
    QGVAR(underwaterRadio),
    "CHECKBOX",
    [localize LSTRING(underwaterRadio_displayName), localize LSTRING(underwaterRadio_description)],
    "TRE",
    true,
    true, // Global: forced the same for everyone, set by the server/mission
    {}
] call CBA_fnc_addSetting;

[
    QGVAR(restrainedRadio),
    "CHECKBOX",
    [localize LSTRING(restrainedRadio_displayName), localize LSTRING(restrainedRadio_description)],
    "TRE",
    true,
    true, // Global: forced the same for everyone, set by the server/mission
    {}
] call CBA_fnc_addSetting;

[
    QGVAR(roomStrength), "SLIDER", [localize LSTRING(roomStrength_label), localize LSTRING(roomStrength_tip)], "TRE", [0, 1, 1, 2, true], false,
    {["roomStrength", _this] call FUNC(setPluginSetting)}
] call CBA_fnc_addSetting;

[
    QGVAR(hrtfStrength), "SLIDER", [localize LSTRING(hrtfStrength_label), localize LSTRING(hrtfStrength_tip)], "TRE", [0, 1, 1, 2, true], false,
    {["hrtfStrength", _this] call FUNC(setPluginSetting)}
] call CBA_fnc_addSetting;

[
    QGVAR(radioNoiseLevel), "SLIDER", [localize LSTRING(radioNoiseLevel_label), localize LSTRING(radioNoiseLevel_tip)], "TRE", [0, 1, 1, 2, true], false,
    {["radioNoiseLevel", _this] call FUNC(setPluginSetting)}
] call CBA_fnc_addSetting;

[
    QGVAR(sidetone), "SLIDER", [localize LSTRING(sidetone_label), localize LSTRING(sidetone_tip)], "TRE", [0, 1, 0, 2, true], false,
    {["sidetone", _this] call FUNC(setPluginSetting)}
] call CBA_fnc_addSetting;

[QGVAR(allowTalkers), "CHECKBOX", [localize LSTRING(allowTalkers_label), localize LSTRING(allowTalkers_tip)], "TRE", false, 1] call CBA_fnc_addSetting;
[QGVAR(showTalkers), "CHECKBOX", [localize LSTRING(showTalkers_label), localize LSTRING(showTalkers_tip)], "TRE", false] call CBA_fnc_addSetting;
[QGVAR(talkerPosition), "LIST", [localize LSTRING(talkerPosition_label), localize LSTRING(talkerPosition_tip)], "TRE", [[0, 1], [localize LSTRING(choiceLeft), localize LSTRING(choiceRight)], 1]] call CBA_fnc_addSetting;

[QGVAR(squelchTail), "CHECKBOX", [localize LSTRING(squelchTail_label), localize LSTRING(squelchTail_tip)], "TRE", true] call CBA_fnc_addSetting;
[QGVAR(rxSoundStyle), "LIST", [localize LSTRING(rxSoundStyle_label), localize LSTRING(rxSoundStyle_tip)], "TRE", [[0, 1, 2], [localize LSTRING(choiceStatic), localize LSTRING(choiceTones), localize LSTRING(choiceClassicclick)], 1]] call CBA_fnc_addSetting;
[QGVAR(ignoreEarplugs), "CHECKBOX", [localize LSTRING(ignoreEarplugs_label), localize LSTRING(ignoreEarplugs_tip)], "TRE", true] call CBA_fnc_addSetting;
[QGVAR(rememberRadio), "CHECKBOX", [localize LSTRING(rememberRadio_label), localize LSTRING(rememberRadio_tip)], "TRE", false] call CBA_fnc_addSetting;
[QGVAR(radioHints), "CHECKBOX", [localize LSTRING(radioHints_label), localize LSTRING(radioHints_tip)], "TRE", true] call CBA_fnc_addSetting;
