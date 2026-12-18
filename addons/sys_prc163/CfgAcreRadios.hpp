class CfgAcreComponents {
    class ACRE_BaseRadio;

    class ACRE_PRC163_base: ACRE_BaseRadio {
        class Interfaces;
        isAcre = 1;
    };

    class ACRE_PRC163: ACRE_PRC163_base {
        name = QUOTE(NAME_PRC163);
        sinadRating = -118;
        sensitivityMin = -118;
        sensitivityMax = -88; // sensitivityMin + 30 dB: the plugin's radio sound goes from the noise floor to fully quieted over 30 dB
        // sys_jamming idle noise: the squelch level of fnc_handleMultipleTransmissions, -116 + the channel squelch (dBm)
        tre_squelchBase = SQUELCH_BASE;
        tre_squelchSource = "channel";
        isPackRadio = 0;
        isDeployable = 0;

        // Multi-channel radio: channels received at once (tre_sys_radio_fnc_receiverCount)
        tre_receivers = RECEIVER_COUNT;
        // Bands (MHz) of the radio and, with the "AN/PRC-163 band limits" setting, of each channel (fnc_isInBand).
        // L3Harris data sheet: R/T 1 30-88, 118-174 and 225-512 MHz; R/T 2 225-450 MHz (and 1300-2600 MHz, which
        // has no antenna model in TRE yet).
        tre_band[] = {30, 512};
        tre_receiverBands[] = {
            {{30, 88}, {118, 174}, {225, 512}},
            {{225, 450}}
        };

        connectors[] = {
            {"Antenna", ACRE_CONNECTOR_TNC},
            {"Audio/Data", ACRE_CONNECTOR_U_283}
        };
        defaultComponents[] = {
            {0, "ACRE_100CM_VHF_TNC"}
        };

        class InterfaceClasses {
            CfgAcreDataInterface = "DefaultRadioInterface";
            CfgAcreInteractInterface = "DefaultRadioInterface";
            CfgAcreTransmissionInterface = "DefaultRadioInterface";
            CfgAcrePhysicalInterface = "DefaultRadioInterface";
        };

        class Interfaces: Interfaces {
            class CfgAcreDataInterface {
                getListInfo = QFUNC(getListInfo);

                setVolume = QFUNC(setVolume);                       // [0-1], channel in focus
                getVolume = QFUNC(getVolume);                       // [] = 0-1, channel in focus

                setSpatial = QFUNC(setSpatial);                     // channel in focus
                getSpatial = QFUNC(getSpatial);                     // channel in focus, or being transmitted on

                setChannelData = QFUNC(setChannelData);             // [channelNumber, [channelData]]
                getChannelData = QFUNC(getChannelData);             // [channelNumber] = channelData
                getCurrentChannelData = QFUNC(getCurrentChannelData); // channelData (see the function)

                getCurrentChannel = QFUNC(getCurrentChannel);       // [] = channelNumber, channel in focus
                setCurrentChannel = QFUNC(setCurrentChannel);       // [channelNumber], channel in focus

                // Multi-channel radio (tre_sys_radio_fnc_receiverCount)
                getReceiveChannelData = QFUNC(getReceiveChannelData); // [] = channelData per channel ([] out of band)
                getTransmitChannel = QFUNC(getTransmitChannel);     // [] = channelNumber being transmitted on, or -1

                getStates = QFUNC(getStates);
                getState = QFUNC(getState);                         // [stateName] = stateData
                setState = QFUNC(setState);                         // [stateName, stateData]
                setStateCritical = QFUNC(setState);                 // [stateName, stateData], high network priority

                getOnOffState = QFUNC(getOnOffState);               // [] = 0/1
                setOnOffState = QFUNC(setOnOffState);               // [0/1]

                initializeComponent = QFUNC(initializeRadio);

                getChannelDescription = QFUNC(getChannelDescription);

                isExternalAudio = QFUNC(isExternalAudio);
            };

            class CfgAcrePhysicalInterface {
                getExternalAudioPosition = QFUNC(getExternalAudioPosition);
            };

            class CfgAcreTransmissionInterface {
                handleBeginTransmission = QFUNC(handleBeginTransmission);
                handleEndTransmission = QFUNC(handleEndTransmission);

                handleSignalData = QFUNC(handleSignalData);
                handleMultipleTransmissions = QFUNC(handleMultipleTransmissions);

                handlePTTDown = QFUNC(handlePTTDown);               // [channel] or [] for the channel in focus
                handlePTTUp = QFUNC(handlePTTUp);
            };

            class CfgAcreInteractInterface {
                openGui = QFUNC(openGui);                           // [RadioId]
                closeGui = QFUNC(closeGui);                         // []
            };
        };
    };
};
