class CfgAcreComponents {
    class ACRE_ComponentBase {
        simple = 0;
        type = ACRE_COMPONENT_GENERIC;
    };

    class ACRE_BaseRadio: ACRE_ComponentBase {
        type = ACRE_COMPONENT_RADIO;
        isAcre = 1;
        name = "TRE Base Radio";
        antennaLength = 1;
        sinadRating = 1;

        sensitivityMin = -116;
        sensitivityMax = -86; // sensitivityMin + 30 dB: the plugin's radio sound goes from the noise floor to fully quieted over 30 dB
        // Jamming (sys_jamming): the squelch level is tre_squelchBase (dBm) plus the squelch value of the current
        // channel ("channel"), of the radio's state ("state") or nothing ("none")
        tre_squelchBase = -116;
        tre_squelchSource = "channel";

        isDeployable = 0;
        deployedVehicleClass = "";

        class Interfaces {
            class CfgAcreDataInterface {
                getListInfo = QEFUNC(sys_data,noApiSystemFunction);

                setVolume = QEFUNC(sys_data,noApiSystemFunction);                // [0-1]
                getVolume = QEFUNC(sys_data,noApiSystemFunction);                // [] = 0-1

                setSpatial = QEFUNC(sys_data,noApiSystemFunction);
                getSpatial = QEFUNC(sys_data,noApiSystemFunction);

                setChannelData = QEFUNC(sys_data,noApiSystemFunction);            // [channelNumber, [channelData] ]
                getChannelData = QEFUNC(sys_data,noApiSystemFunction);            // [channelNumber] = channelData
                getCurrentChannelData = QEFUNC(sys_data,noApiSystemFunction);        // channelData (of current channel)


                getCurrentChannel = QEFUNC(sys_data,noApiSystemFunction);        // [] = channelNumber
                setCurrentChannel = QEFUNC(sys_data,noApiSystemFunction);        // [channelNumber]

                getStates = QEFUNC(sys_data,noApiSystemFunction);                // [] = [ [stateName, stateData], [stateName, stateData] ]
                getState = QEFUNC(sys_data,noApiSystemFunction);                // [stateName] = stateData
                setState = QEFUNC(sys_data,noApiSystemFunction);                // [stateName, stateData] = sets state
                setStateCritical = QEFUNC(sys_data,noApiSystemFunction);                // [stateName, stateData] = sets state


                getOnOffState = QEFUNC(sys_data,noApiSystemFunction);            // [] = 0/1
                setOnOffState = QEFUNC(sys_data,noApiSystemFunction);            // [ZeroOrOne]

                initializeComponent = QEFUNC(sys_data,noApiSystemFunction);

                getChannelDescription = QEFUNC(sys_data,noApiSystemFunction);

                isExternalAudio = QEFUNC(sys_data,noApiSystemFunction);
                getExternalAudioPosition = QEFUNC(sys_data,noApiSystemFunction);


            };

            class CfgAcreTransmissionInterface {
                handleBeginTransmission = QEFUNC(sys_data,noApiSystemFunction);
                handleEndTransmission = QEFUNC(sys_data,noApiSystemFunction);

                handleSignalData = QEFUNC(sys_data,noApiSystemFunction);
                handleMultipleTransmissions = QEFUNC(sys_data,noApiSystemFunction);

                handlePTTDown = QEFUNC(sys_data,noApiSystemFunction);
                handlePTTUp = QEFUNC(sys_data,noApiSystemFunction);
            };

            class CfgAcreInteractInterface {
                openGui = QEFUNC(sys_data,noApiSystemFunction);                // [RadioId]
                closeGui = QEFUNC(sys_data,noApiSystemFunction);                // []
            };
        };
    };

    class ACRE_BaseRack : ACRE_ComponentBase {
        type = ACRE_COMPONENT_RACK;
        isAcre = 1;
        name = "TRE Rack";

        // Amplification
        // Speaker
        // Antenna slots.
        connectors[] = {};
        defaultComponents[] = {};

        class Interfaces {
            class CfgAcreDataInterface {
                getState                    = "tre_sys_rack_fnc_getState";
                setState                    = "tre_sys_rack_fnc_setState";
                handleComponentMessage      = "tre_sys_data_fnc_noApiSystemFunction";

                initializeComponent         = "tre_sys_data_fnc_noApiSystemFunction";

                attachComponent             = "tre_sys_data_fnc_noApiSystemFunction";
                detachComponent             = "tre_sys_data_fnc_noApiSystemFunction";
                mountRadio                  = "tre_sys_data_fnc_noApiSystemFunction";
                unmountRadio                = "tre_sys_data_fnc_noApiSystemFunction";
                mountableRadio              = "tre_sys_data_fnc_noApiSystemFunction";
            };
        };
    };
};
