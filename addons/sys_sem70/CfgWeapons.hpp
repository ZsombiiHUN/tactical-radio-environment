class CfgWeapons {
    class ACRE_BaseRadio;
    class CBA_MiscItem_ItemInfo;

    class ACRE_SEM70: ACRE_BaseRadio {
        // TRE radio sound (microphone, voice coding, receiver and speaker), see extensions/src/ACRE2Core/RadioVoice.h
        tre_rxSoundType = "Vintage";
        tre_soundModel = 7;
        // TRE radio framework (docs/wiki/frameworks/creating-new-radio.md)
        tre_gesture = "headset";
        tre_audioPaths[] = {"INTSPEAKER", "HEADSET"};
        tre_speakerAudioPath = "INTSPEAKER";
        tre_headsetAudioPath = "HEADSET";
        tre_racks[] = {"ACRE_SEM90"};
        displayName = QUOTE(NAME_SEM70);
        useActionTitle = QUOTE(NAME_SEM70);
        picture = QPATHTOF(data\ui\sem70_icon.paa);
        model = QPATHTOF(data\model\sem70.p3d);
        descriptionShort = "Sender/Empfänger, mobil SEM 70";

        scopeCurator = 2;
        scope = 2;

        class ItemInfo: CBA_MiscItem_ItemInfo {
            mass = 120;
            allowedSlots[] = {901};
            scope = 0;
        };

        class Library {
            libTextDesc = QUOTE(NAME_SEM70);
        };

        // Arsenal stats (ACE Arsenal and the Virtual Arsenal, see addons/arsenal), checked by tools/radio_stats_checker.py
        EGVAR(arsenalStats,frequencyMin) = 30e6; // Hz
        EGVAR(arsenalStats,frequencyMax) = 79.975e6; // Hz
        EGVAR(arsenalStats,transmitPower) = 4000; // mW, highest
        EGVAR(arsenalStats,rackPower) = 40000; // mW, in its vehicle rack (SEM 90, 10x)
        EGVAR(arsenalStats,range)[] = {6400, 11100, 4800, 8600}; // m, flat ground: open clear, open max, town clear, town max (propagation model)
        EGVAR(arsenalStats,voice) = 0; // analog FM only
        EGVAR(arsenalStats,modes)[] = {"singleChannel", "sem70AKW"}; // CfgAcreRadioModes it talks in
        EGVAR(arsenalStats,externalSpeaker) = 1;
    };

    RADIO_ID_LIST(ACRE_SEM70)
};
