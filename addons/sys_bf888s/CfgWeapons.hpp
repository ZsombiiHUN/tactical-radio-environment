class CfgWeapons {
    class ACRE_BaseRadio;
    class CBA_MiscItem_ItemInfo;

    class ACRE_BF888S: ACRE_BaseRadio {
        // TRE radio sound (microphone, voice coding, receiver and speaker), see extensions/src/ACRE2Core/RadioVoice.h
        tre_rxSoundType = "Civil";
        tre_soundModel = 8;
        displayName = QUOTE(NAME_BF888S);
        useActionTitle = QUOTE(NAME_BF888S);
        picture = QPATHTOF(Data\static\bf888s_icon.paa);
        model = QPATHTOF(Data\models\acre_bf888s_model.p3d);
        descriptionShort = "Beofeng BF-888S UHF Radio";

        scopeCurator = 2;
        scope = 2;

        class ItemInfo: CBA_MiscItem_ItemInfo {
            mass = 8;
            scope = 0;
        };

        class Library {
            libTextDesc = QUOTE(NAME_BF888S);
        };

        // Arsenal stats (ACE Arsenal and the Virtual Arsenal, see addons/arsenal), checked by tools/radio_stats_checker.py
        EGVAR(arsenalStats,frequencyMin) = 400e6; // Hz
        EGVAR(arsenalStats,frequencyMax) = 470e6; // Hz
        EGVAR(arsenalStats,transmitPower) = 5000; // mW, highest
        EGVAR(arsenalStats,range)[] = {5900, 10300, 5800, 10100}; // m, flat ground: open clear, open max, town clear, town max (propagation model)
        EGVAR(arsenalStats,voice) = 0; // analog FM only
        EGVAR(arsenalStats,modes)[] = {"singleChannel"}; // CfgAcreRadioModes it talks in
    };

    RADIO_ID_LIST(ACRE_BF888S)
};
