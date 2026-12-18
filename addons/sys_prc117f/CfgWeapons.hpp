class CfgWeapons {
    class ACRE_BaseRadio;
    class CBA_MiscItem_ItemInfo;

    class ACRE_PRC117F: ACRE_BaseRadio {
        // TRE radio sound (microphone, voice coding, receiver and speaker), see extensions/src/ACRE2Core/RadioVoice.h
        tre_rxSoundType = "Modern";
        tre_soundModel = 4;
        // TRE radio framework (docs/wiki/frameworks/creating-new-radio.md)
        tre_gesture = "headset";
        tre_channelNameField = "name";
        tre_sidePresets = 1;
        tre_racks[] = {"ACRE_VRC103"};
        displayName = QUOTE(NAME_PRC117F);
        useActionTitle = QUOTE(NAME_PRC117F);
        //model = QPATHTOF(Data\Models\PRC117F.p3d);
        picture = QPATHTOF(Data\PRC117F_ico.paa);
        descriptionShort = "AN/PRC-117F Manpack Radio";
        scopeCurator = 2;
        scope = 2;

        class ItemInfo: CBA_MiscItem_ItemInfo {
            mass = 120;
            allowedSlots[] = {901};
            scope = 0;
         };

        class Library {
            libTextDesc = QUOTE(NAME_PRC117F);
        };
        
        // Arsenal stats (ACE Arsenal and the Virtual Arsenal, see addons/arsenal), checked by tools/radio_stats_checker.py
        EGVAR(arsenalStats,frequencyMin) = 30e6; // Hz
        EGVAR(arsenalStats,frequencyMax) = 512e6; // Hz
        EGVAR(arsenalStats,transmitPowerMin) = 1000; // mW
        EGVAR(arsenalStats,transmitPower) = 20000; // mW, highest
        EGVAR(arsenalStats,rackPower) = 50000; // mW, in its vehicle rack (AN/VRC-103)
        EGVAR(arsenalStats,range)[] = {11100, 18600, 8800, 15000}; // m, flat ground: open clear, open max, town clear, town max (propagation model)
        EGVAR(arsenalStats,voice) = 1; // analog FM, digital on encrypted channels
        EGVAR(arsenalStats,modes)[] = {"singleChannel"}; // CfgAcreRadioModes it talks in
    };

    RADIO_ID_LIST(ACRE_PRC117F)
};
