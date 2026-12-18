class CfgWeapons {
    class ACRE_BaseRadio;
    class CBA_MiscItem_ItemInfo;

    class ACRE_PRC152: ACRE_BaseRadio {
        // TRE radio sound (microphone, voice coding, receiver and speaker), see extensions/src/ACRE2Core/RadioVoice.h
        tre_rxSoundType = "Modern";
        tre_soundModel = 3;
        // TRE radio framework (docs/wiki/frameworks/creating-new-radio.md)
        tre_gesture = "headset";
        tre_fastChannelWrap = 99;
        tre_audioPaths[] = {"INTAUDIO", "TOPAUDIO"};
        tre_speakerAudioPath = "INTAUDIO";
        tre_headsetAudioPath = "TOPAUDIO";
        tre_channelNameField = "description";
        tre_sidePresets = 1;
        tre_racks[] = {"ACRE_VRC110"};
        displayName = QUOTE(NAME_PRC152);
        useActionTitle = QUOTE(NAME_PRC152);
        model = QPATHTOF(Data\Models\PRC152.p3d);
        picture = QPATHTOF(Data\PRC152c_ico.paa);
        descriptionShort = "AN/PRC-152 VHF/UHF Radio";
        scopeCurator = 2;
        scope = 2;

        class ItemInfo: CBA_MiscItem_ItemInfo {
            mass = 8;
            scope = 0;
        };

        class Library {
            libTextDesc = QUOTE(NAME_PRC152);
        };

        // Arsenal stats (ACE Arsenal and the Virtual Arsenal, see addons/arsenal), checked by tools/radio_stats_checker.py
        EGVAR(arsenalStats,frequencyMin) = 30e6; // Hz
        EGVAR(arsenalStats,frequencyMax) = 512e6; // Hz
        EGVAR(arsenalStats,transmitPower) = 5000; // mW, highest
        EGVAR(arsenalStats,rackPower) = 20000; // mW, in its vehicle rack (AN/VRC-110)
        EGVAR(arsenalStats,range)[] = {7600, 13100, 5900, 10300}; // m, flat ground: open clear, open max, town clear, town max (propagation model)
        EGVAR(arsenalStats,voice) = 1; // analog FM, digital on encrypted channels
        EGVAR(arsenalStats,modes)[] = {"singleChannel"}; // CfgAcreRadioModes it talks in
        EGVAR(arsenalStats,externalSpeaker) = 1;
    };

    RADIO_ID_LIST(ACRE_PRC152)
};
