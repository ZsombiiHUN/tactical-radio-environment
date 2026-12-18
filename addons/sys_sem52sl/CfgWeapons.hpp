class CfgWeapons {
    class ACRE_BaseRadio;
    class CBA_MiscItem_ItemInfo;

    class ACRE_SEM52SL: ACRE_BaseRadio {
        // TRE radio sound (microphone, voice coding, receiver and speaker), see extensions/src/ACRE2Core/RadioVoice.h
        tre_rxSoundType = "Vintage";
        tre_soundModel = 6;
        // TRE radio framework (docs/wiki/frameworks/creating-new-radio.md)
        tre_audioPaths[] = {"INTSPEAKER", "HEADSET"};
        tre_speakerAudioPath = "INTSPEAKER";
        tre_headsetAudioPath = "HEADSET";
        displayName = QUOTE(NAME_SEM52SL);
        useActionTitle = QUOTE(NAME_SEM52SL);
        picture = QPATHTOF(data\ui\sem52sl_icon.paa);
        model = QPATHTOF(Data\model\sem52sl.p3d);
        descriptionShort = "Sender/Empfänger, mobil SEM 52 SL";

        scopeCurator = 2;
        scope = 2;

        class ItemInfo: CBA_MiscItem_ItemInfo {
            mass = 8;
            scope = 0;
        };

        class Library {
            libTextDesc = QUOTE(NAME_SEM52SL);
        };

        // Arsenal stats (ACE Arsenal and the Virtual Arsenal, see addons/arsenal), checked by tools/radio_stats_checker.py
        EGVAR(arsenalStats,frequencyMin) = 46e6; // Hz
        EGVAR(arsenalStats,frequencyMax) = 65.975e6; // Hz
        EGVAR(arsenalStats,transmitPower) = 1000; // mW, highest
        EGVAR(arsenalStats,range)[] = {4300, 7600, 3300, 5900}; // m, flat ground: open clear, open max, town clear, town max (propagation model)
        EGVAR(arsenalStats,voice) = 0; // analog FM only
        EGVAR(arsenalStats,modes)[] = {"singleChannel"}; // CfgAcreRadioModes it talks in
        EGVAR(arsenalStats,externalSpeaker) = 1;
    };

    RADIO_ID_LIST(ACRE_SEM52SL)
};
