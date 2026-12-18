class CfgWeapons {
    class ACRE_BaseRadio;
    class CBA_MiscItem_ItemInfo;

    class ACRE_PRC148: ACRE_BaseRadio {
        // TRE radio sound (microphone, voice coding, receiver and speaker), see extensions/src/ACRE2Core/RadioVoice.h
        tre_rxSoundType = "Modern";
        tre_soundModel = 2;
        // TRE radio framework (docs/wiki/frameworks/creating-new-radio.md)
        tre_gesture = "headset";
        tre_fastChannelBlock = 16;
        tre_audioPaths[] = {"INTAUDIO", "TOPAUDIO", "TOPSIDETON", "SIDEAUDIO", "SIDESIDETON"};
        tre_speakerAudioPath = "INTAUDIO";
        tre_headsetAudioPath = "TOPAUDIO";
        tre_channelNameField = "label";
        tre_sidePresets = 1;
        tre_racks[] = {"ACRE_VRC111"};
        displayName = QUOTE(NAME_PRC148);
        useActionTitle = QUOTE(NAME_PRC148);
        model = QPATHTOF(Data\models\prc148.p3d);
        picture = QPATHTOF(Data\static\prc148_icon.paa);
        descriptionShort = "AN/PRC-148 Radio";
        scopeCurator = 2;
        scope = 2;

        class ItemInfo: CBA_MiscItem_ItemInfo {
            mass = 8;
            scope = 0;
        };

        class Library {
            libTextDesc = QUOTE(NAME_PRC148);
        };

        // Arsenal stats (ACE Arsenal and the Virtual Arsenal, see addons/arsenal), checked by tools/radio_stats_checker.py
        EGVAR(arsenalStats,frequencyMin) = 30e6; // Hz
        EGVAR(arsenalStats,frequencyMax) = 512e6; // Hz
        EGVAR(arsenalStats,transmitPower) = 5000; // mW, highest
        EGVAR(arsenalStats,rackPower) = 20000; // mW, in its vehicle rack (AN/VRC-111)
        EGVAR(arsenalStats,range)[] = {7200, 12500, 5600, 9900}; // m, flat ground: open clear, open max, town clear, town max (propagation model)
        EGVAR(arsenalStats,voice) = 1; // analog FM, digital on encrypted channels
        EGVAR(arsenalStats,modes)[] = {"singleChannel"}; // CfgAcreRadioModes it talks in
        EGVAR(arsenalStats,externalSpeaker) = 1;
    };
    RADIO_ID_LIST(ACRE_PRC148)

};
