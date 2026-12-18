class CfgWeapons {
    class ACRE_BaseRadio;
    class CBA_MiscItem_ItemInfo;

    class ACRE_PRC163: ACRE_BaseRadio {
        // TRE radio sound (microphone, voice coding, receiver and speaker), see extensions/src/ACRE2Core/RadioVoice.h
        tre_rxSoundType = "Modern";
        tre_soundModel = 11;
        // TRE radio framework (docs/wiki/frameworks/creating-new-radio.md)
        tre_audioPaths[] = {"INTAUDIO", "TOPAUDIO"};
        tre_speakerAudioPath = "INTAUDIO";
        tre_headsetAudioPath = "TOPAUDIO";
        tre_channelNameField = "description";
        tre_sidePresets = 1;
        tre_gesture = "headset";
        tre_fastChannelWrap = PRESET_COUNT;
        tre_compatibleAntennas[] = {"ACRE_243CM_VHF_TNC", "ACRE_643CM_VHF_TNC"};
        displayName = QUOTE(NAME_PRC163);
        useActionTitle = QUOTE(NAME_PRC163);
        model = QPATHTOF(data\radio.p3d);
        picture = QPATHTOF(data\icon.paa);
        descriptionShort = CSTRING(descriptionShort);
        scopeCurator = 2;
        scope = 2;

        class ItemInfo: CBA_MiscItem_ItemInfo {
            mass = 28; // 1.25 kg with battery
            scope = 0;
        };

        class Library {
            libTextDesc = QUOTE(NAME_PRC163);
        };

        // Arsenal stats (ACE Arsenal and the Virtual Arsenal, see addons/arsenal), checked by tools/radio_stats_checker.py
        EGVAR(arsenalStats,frequencyMin) = 30e6; // Hz
        EGVAR(arsenalStats,frequencyMax) = 512e6; // Hz (the real L and S bands have no antenna model in TRE yet)
        EGVAR(arsenalStats,transmitPowerMin) = 250; // mW
        EGVAR(arsenalStats,transmitPower) = 5000; // mW, highest (line of sight)
        EGVAR(arsenalStats,range)[] = {7600, 13100, 5900, 10300}; // m, flat ground: open clear, open max, town clear, town max (propagation model)
        EGVAR(arsenalStats,voice) = 1; // analog FM, digital on encrypted channels
        EGVAR(arsenalStats,modes)[] = {"singleChannel"}; // CfgAcreRadioModes it talks in
        EGVAR(arsenalStats,externalSpeaker) = 1;
    };

    RADIO_ID_LIST(ACRE_PRC163)
};
