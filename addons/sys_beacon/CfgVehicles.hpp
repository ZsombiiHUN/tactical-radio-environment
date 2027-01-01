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

    class Logic;
    class Module_F: Logic {};
    // Zeus: on an object or on the ground, adds, changes or removes a beacon
    class GVAR(zeusModuleBeacon): Module_F {
        scope = 1;
        scopeCurator = 2;
        displayName = CSTRING(zeusModuleBeacon);
        author = ECSTRING(main,Author);
        category = QEGVAR(api,mission_setup); // "TRE", from the API addon
        icon = "\a3\Modules_F_Curator\Data\iconRadio_ca.paa";
        portrait = "\a3\Modules_F_Curator\Data\portraitRadio_ca.paa";

        function = QFUNC(zeusModuleBeacon);
        functionPriority = 1;
        isGlobal = 1;
        isTriggerActivated = 0;
        curatorCanAttach = 1;
    };
};
