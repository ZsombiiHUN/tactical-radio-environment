class CfgWeapons {
    class ACRE_BaseRadio;
    class CBA_MiscItem_ItemInfo;

    class ACRE_PRC77: ACRE_BaseRadio {
        // TRE radio sound (microphone, voice coding, receiver and speaker), see extensions/src/ACRE2Core/RadioVoice.h
        tre_rxSoundType = "Vintage";
        tre_soundModel = 5;
        // TRE radio framework (docs/wiki/frameworks/creating-new-radio.md)
        tre_sidePresets = 1;
        tre_racks[] = {"ACRE_VRC64"};
        displayName = QUOTE(NAME_PRC77);
        useActionTitle = QUOTE(NAME_PRC77);
        model = QPATHTOF(Data\models\prc_77.p3d);
        picture = QPATHTOF(Data\prc77_icon.paa);
        descriptionShort = "AN/PRC-77 Manpack Radio";
        scopeCurator = 2;
        scope = 2;

        class ItemInfo: CBA_MiscItem_ItemInfo {
            mass = 120;
            allowedSlots[] = {901};
            scope = 0;
         };

        class Library {
            libTextDesc = QUOTE(NAME_PRC77);
        };
        
        // Arsenal stats (ACE Arsenal and the Virtual Arsenal, see addons/arsenal), checked by tools/radio_stats_checker.py
        EGVAR(arsenalStats,frequencyMin) = 30e6; // Hz
        EGVAR(arsenalStats,frequencyMax) = 75.95e6; // Hz
        EGVAR(arsenalStats,transmitPowerMin) = 2600; // mW
        EGVAR(arsenalStats,transmitPower) = 4000; // mW, highest
        EGVAR(arsenalStats,rackPower) = 50000; // mW, in its vehicle rack (AN/VRC-64)
        EGVAR(arsenalStats,range)[] = {10900, 18300, 8400, 14400}; // m, flat ground: open clear, open max, town clear, town max (propagation model)
        EGVAR(arsenalStats,voice) = 0; // analog FM only
        EGVAR(arsenalStats,modes)[] = {"singleChannel"}; // CfgAcreRadioModes it talks in
    };

    RADIO_ID_LIST(ACRE_PRC77)
};
