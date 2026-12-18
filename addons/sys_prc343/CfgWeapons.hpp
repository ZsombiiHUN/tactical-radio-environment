class CfgWeapons {
    class ACRE_BaseRadio;
    class CBA_MiscItem_ItemInfo;

    // replace ItemRadios icon with the 343 icon for stupid people

    class ACRE_PRC343: ACRE_BaseRadio {
        // TRE radio sound (microphone, voice coding, receiver and speaker), see extensions/src/ACRE2Core/RadioVoice.h
        tre_rxSoundType = "Digital";
        tre_soundModel = 1;
        // TRE radio framework (docs/wiki/frameworks/creating-new-radio.md)
        tre_fastChannelBlock = 16;
        tre_sidePresets = 1;
        tre_digitalVoiceOnly = 1; // CVSD over DSSS, no analog voice: no squelch tail
        displayName = QUOTE(NAME_PRC343);
        useActionTitle = QUOTE(NAME_PRC343);
        picture = QPATHTOF(Data\static\prc343_icon.paa);
        model = QPATHTOF(Data\models\acre_prc343_model.p3d);
        descriptionShort = "AN/PRC-343 PRR Radio";

        scopeCurator = 2;
        scope = 2;

        class ItemInfo: CBA_MiscItem_ItemInfo {
            mass = 8;
            scope = 0;
        };

        class Library {
            libTextDesc = QUOTE(NAME_PRC343);
        };

        // Arsenal stats (ACE Arsenal and the Virtual Arsenal, see addons/arsenal), checked by tools/radio_stats_checker.py
        EGVAR(arsenalStats,frequencyMin) = 2.4e9; // Hz
        EGVAR(arsenalStats,frequencyMax) = 2.483e9; // Hz
        EGVAR(arsenalStats,transmitPower) = 100; // mW, highest
        EGVAR(arsenalStats,range)[] = {550, 740, 500, 660}; // m, flat ground: open clear, open max, town clear, town max (propagation model)
        EGVAR(arsenalStats,voice) = 2; // digital only
        EGVAR(arsenalStats,modes)[] = {"singleChannelPRR"}; // CfgAcreRadioModes it talks in
    };

    RADIO_ID_LIST(ACRE_PRC343)
};
