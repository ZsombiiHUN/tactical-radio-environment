#include "script_component.hpp"

class CfgPatches {
    class ADDON {
        name = COMPONENT_NAME;
        units[] = {"TRE_BeaconStation"};
        weapons[] = {BEACON_ITEM, RECEIVER_ITEM};
        requiredVersion = REQUIRED_VERSION;
        requiredAddons[] = {"tre_main", "tre_api", "tre_sys_antenna", "tre_sys_fonts", "tre_sys_gui", "tre_sys_jamming", "tre_sys_sounds"};
        author = ECSTRING(main,Author);
        url = ECSTRING(main,URL);
        VERSION_CONFIG;
    };
};

class CfgWeapons {
    class CBA_MiscItem;
    class CBA_MiscItem_ItemInfo;
    class TRE_EmergencyBeacon: CBA_MiscItem {
        scope = 2;
        scopeCurator = 2;
        author = ECSTRING(main,Author);
        displayName = CSTRING(beacon);
        descriptionShort = CSTRING(beaconDescription);
        picture = QPATHTOF(rb2_icon_ca.paa);
        model = QPATHTOF(rb2.p3d);
        class ItemInfo: CBA_MiscItem_ItemInfo {
            mass = 4;
        };
    };
    class TRE_DirectionFinder: CBA_MiscItem {
        scope = 2;
        scopeCurator = 2;
        author = ECSTRING(main,Author);
        displayName = CSTRING(receiver);
        descriptionShort = CSTRING(receiverDescription);
        picture = QPATHTOF(df2_icon_ca.paa);
        model = QPATHTOF(df2.p3d);
        class ItemInfo: CBA_MiscItem_ItemInfo {
            mass = 8;
        };
    };
};

class CfgVehicles {
    class House;
    class TRE_BeaconStation: House {
        scope = 2;
        scopeCurator = 2;
        displayName = CSTRING(beacon);
        author = ECSTRING(main,Author);
        model = QPATHTOF(rb2.p3d);
        editorCategory = "EdCat_Things";
        editorSubcategory = "EdSubcat_Communication";
        vehicleClass = "Items";
        mapSize = 0.4;
        armor = 5;
        destrType = "DestructNo";
    };
};

class CfgSounds {
    class TRE_BeaconPulse {
        name = "TRE_BeaconPulse";
        sound[] = {QPATHTOF(pulse.ogg), 1, 1};
        titles[] = {};
    };
};

class CfgAcreSounds {
    class TRE_BeaconPulse {
        sound = QPATHTOF(pulse.b64);
    };
};

class CfgFunctions {
    class tre_api {
        class Beacons {
            PATHTO_FNC(addBeacon);
            PATHTO_FNC(setBeaconState);
            PATHTO_FNC(removeBeacon);
        };
    };
};

class CfgRemoteExec {
    class Functions {
        class DFUNC(dropBeacon) {
            allowedTargets = 2;
            jip = 0;
        };
        class DFUNC(requestMode) {
            allowedTargets = 2;
            jip = 0;
        };
    };
};

class Extended_PreStart_EventHandlers {
    class ADDON {
        init = QUOTE(call COMPILE_SCRIPT(XEH_preStart));
    };
};

class Extended_PreInit_EventHandlers {
    class ADDON {
        init = QUOTE(call COMPILE_SCRIPT(XEH_preInit));
    };
};

class Extended_PostInit_EventHandlers {
    class ADDON {
        init = QUOTE(call COMPILE_SCRIPT(XEH_postInit));
    };
};

#include "RscTitles.hpp"
