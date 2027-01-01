[
    QGVAR(volumeColorScale),
    "LIST",
    [LSTRING(VolumeColorScale_DisplayName), LSTRING(VolumeColorScale_Description)],
    ELSTRING(sys_core,CategoryUI),
    [
        [
            VOLUME_COLOR_SCALE_YELLOW_ORANGE_RED,
            VOLUME_COLOR_SCALE_GREEN_ORANGE_RED,
            VOLUME_COLOR_SCALE_BLUE_MAGENTA_RED
        ],
        [
            LSTRING(YellowOrangeRed),
            LSTRING(GreenOrangeRed),
            LSTRING(BlueMagentaRed)
        ],
        0
    ],
    false
] call CBA_fnc_addSetting;

[
    QGVAR(vehicleInfoMode),
    "LIST",
    [LSTRING(VehicleInfoMode_DisplayName), LSTRING(VehicleInfoMode_Description)],
    ELSTRING(sys_core,CategoryUI),
    [
        [VEHICLE_INFO_ALWAYS, VEHICLE_INFO_SELECTING, VEHICLE_INFO_NEVER],
        [LSTRING(VehicleInfoMode_Always), LSTRING(VehicleInfoMode_Selecting), LSTRING(VehicleInfoMode_Never)],
        0
    ],
    false,
    {
        if (!hasInterface || {isNull (missionNamespace getVariable ["acre_player", objNull])}) exitWith {};
        [vehicle acre_player, acre_player] call EFUNC(sys_intercom,updateVehicleInfoText);
    }
] call CBA_fnc_addSetting;

[
    QGVAR(initialVoiceLevel),
    "LIST",
    [LSTRING(InitialVoiceLevel_DisplayName), LSTRING(InitialVoiceLevel_Description)],
    "TRE",
    [
        [0, 0.25, 0.5, 0.75, 1],
        [LSTRING(VoiceLevelWhisper), LSTRING(VoiceLevelQuiet), LSTRING(VoiceLevelNormal), LSTRING(VoiceLevelLoud), LSTRING(VoiceLevelShout)],
        2
    ],
    false
] call CBA_fnc_addSetting;

[
    QGVAR(initialVoiceLevelLeader),
    "LIST",
    [LSTRING(InitialVoiceLevelLeader_DisplayName), LSTRING(InitialVoiceLevelLeader_Description)],
    "TRE",
    [
        [VOICE_LEVEL_SAME, 0, 0.25, 0.5, 0.75, 1],
        [LSTRING(InitialVoiceLevelLeader_Same), LSTRING(VoiceLevelWhisper), LSTRING(VoiceLevelQuiet), LSTRING(VoiceLevelNormal), LSTRING(VoiceLevelLoud), LSTRING(VoiceLevelShout)],
        0
    ],
    false
] call CBA_fnc_addSetting;
