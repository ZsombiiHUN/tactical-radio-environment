class RscTitles {
    #define VOLUME_CONTROL_POSITION \
        x = QUOTE(profileNamespace getVariable [ARR_2('TRIPLES(IGUI,GVAR(voiceLevel),X)',VOLUME_CONTROL_DEFAULT_X)]); \
        y = QUOTE(profileNamespace getVariable [ARR_2('TRIPLES(IGUI,GVAR(voiceLevel),Y)',VOLUME_CONTROL_DEFAULT_Y)]); \
        w = QUOTE(profileNamespace getVariable [ARR_2('TRIPLES(IGUI,GVAR(voiceLevel),W)',VOLUME_CONTROL_DEFAULT_W)]); \
        h = QUOTE(profileNamespace getVariable [ARR_2('TRIPLES(IGUI,GVAR(voiceLevel),H)',VOLUME_CONTROL_DEFAULT_H)]); \

    // Voice level: icon, five stepped bars and the level name.
    // Children are placed by fnc_showVoiceLevel relative to the group size, so the layout editor can resize it.
    class GVAR(VolumeControl) {
        idd = -1;
        fadeIn = 0;
        fadeOut = 0;
        duration = 999999;
        class controls {
            class VoiceLevel: RscControlsGroupNoScrollbars {
                idc = -1;
                onLoad = QUOTE(with uiNamespace do {GVAR(voiceLevelDisplay) = _this select 0});
                VOLUME_CONTROL_POSITION
                class controls {
                    class Background: RscText {
                        idc = IDC_VOICE_LEVEL_BACKGROUND;
                        colorBackground[] = {0, 0, 0, 0.5};
                        x = 0;
                        y = 0;
                        w = 0;
                        h = 0;
                    };
                    class Icon: RscPicture {
                        idc = IDC_VOICE_LEVEL_ICON;
                        text = QPATHTOF(data\ui\voice_level_ca.paa);
                        colorText[] = {1, 1, 1, 0.94};
                        x = 0;
                        y = 0;
                        w = 0;
                        h = 0;
                    };
                    #define VOICE_LEVEL_BAR(N) class Bar##N: RscText { \
                        idc = IDC_VOICE_LEVEL_BAR + N; \
                        colorBackground[] = {1, 1, 1, 0.22}; \
                        x = 0; \
                        y = 0; \
                        w = 0; \
                        h = 0; \
                    }
                    VOICE_LEVEL_BAR(0);
                    VOICE_LEVEL_BAR(1);
                    VOICE_LEVEL_BAR(2);
                    VOICE_LEVEL_BAR(3);
                    VOICE_LEVEL_BAR(4);
                    class Name: RscText {
                        idc = IDC_VOICE_LEVEL_NAME;
                        font = "RobotoCondensed";
                        colorText[] = {1, 1, 1, 0.94};
                        shadow = 0;
                        x = 0;
                        y = 0;
                        w = 0;
                        h = 0;
                    };
                };
            };
        };
    };

    #define VEHICLE_INFO_POSITION \
        x = QUOTE(profileNamespace getVariable [ARR_2('TRIPLES(IGUI,grid_ACRE_vehicleInfo,X)',VEHICLE_INFO_DEFAULT_X)]); \
        y = QUOTE(profileNamespace getVariable [ARR_2('TRIPLES(IGUI,grid_ACRE_vehicleInfo,Y)',VEHICLE_INFO_DEFAULT_Y)]); \
        w = QUOTE(profileNamespace getVariable [ARR_2('TRIPLES(IGUI,grid_ACRE_vehicleInfo,W)',VEHICLE_INFO_DEFAULT_W)]); \
        h = QUOTE(profileNamespace getVariable [ARR_2('TRIPLES(IGUI,grid_ACRE_vehicleInfo,H)',VEHICLE_INFO_DEFAULT_H)]); \

    class GVAR(vehicleInfo) {
        idd = -1;
        fadeIn = 0;
        fadeOut = 0;
        duration = 999999;
        class controls {
            class VehicleInfoControlsGroup: RscControlsGroupNoScrollbars {
                idc = -1;
                onLoad = QUOTE(with uiNamespace do {ACRE_VehicleInfo = _this select 0});
                VEHICLE_INFO_POSITION
                class controls {
                    class VehicleInfoBackground: RscText {
                        idc = 1;
                        colorBackground[] = IGUI_BCG_COLOR;
                    };
                    class VehicleInfoText: RscStructuredText {
                        idc = 2;
                        w = QUOTE(VEHICLE_INFO_DEFAULT_W);
                    };
                };
            };
        };
    };
};
