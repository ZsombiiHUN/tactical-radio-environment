class CfgWeapons {
    class CBA_MiscItem;
    class CBA_MiscItem_ItemInfo;
    class TRE_SoldierJammer: CBA_MiscItem {
        scope = 2;
        scopeCurator = 2;
        author = ECSTRING(main,Author);
        displayName = CSTRING(soldier_displayName);
        descriptionShort = CSTRING(soldier_description);
        picture = QPATHTOF(data\rj1_icon_ca.paa);
        model = QPATHTOF(data\rj1.p3d);
        class ItemInfo: CBA_MiscItem_ItemInfo {
            mass = 50; // 2.3 kg with battery
        };
    };
};
