class CfgVehicles {
    class Logic;
    class Module_F: Logic {
        class ModuleDescription;
    };

    // Eden: a jammer on every synchronised object, or on the module itself
    class GVAR(moduleJammer): Module_F {
        scope = 2;
        displayName = CSTRING(moduleJammer_displayName);
        author = ECSTRING(main,Author);
        category = QEGVAR(api,mission_setup); // "TRE", from the API addon
        icon = "\a3\Modules_F_Curator\Data\iconRadio_ca.paa";

        function = QFUNC(moduleJammer);
        functionPriority = 10;
        isGlobal = 0; // server only: the jammers are global
        isTriggerActivated = 0;
        isDisposable = 0;

        class Arguments {
            class Power {
                displayName = CSTRING(power_displayName);
                description = CSTRING(power_description);
                typeName = "NUMBER";
                defaultValue = JAMMER_DEFAULT_POWER;
            };
            class BandMin {
                displayName = CSTRING(bandMin_displayName);
                description = CSTRING(band_description);
                typeName = "NUMBER";
                defaultValue = 30;
            };
            class BandMax {
                displayName = CSTRING(bandMax_displayName);
                description = CSTRING(band_description);
                typeName = "NUMBER";
                defaultValue = 88;
            };
            class Sides {
                displayName = CSTRING(sides_displayName);
                description = CSTRING(sides_description);
                typeName = "NUMBER";
                class values {
                    class Owner {
                        name = CSTRING(sides_owner);
                        value = 0;
                        default = 1;
                    };
                    class Nobody {
                        name = CSTRING(sides_nobody);
                        value = 1;
                    };
                    class West {
                        name = "$STR_WEST";
                        value = 2;
                    };
                    class East {
                        name = "$STR_EAST";
                        value = 3;
                    };
                    class Independent {
                        name = "$STR_guerrila";
                        value = 4;
                    };
                };
            };
            class Height {
                displayName = CSTRING(height_displayName);
                description = CSTRING(height_description);
                typeName = "NUMBER";
                defaultValue = -1;
            };
            class On {
                displayName = CSTRING(on_displayName);
                description = CSTRING(on_description);
                typeName = "BOOL";
                defaultValue = 1;
            };
        };

        class ModuleDescription: ModuleDescription {
            description = CSTRING(moduleJammer_description);
            sync[] = {"AnyVehicle", "AnyStaticObject"};
        };
    };

    // Zeus: placed on an object, adds a jammer to it (or removes the one Zeus added before)
    class GVAR(zeusModuleJammer): Module_F {
        scope = 1;
        scopeCurator = 2;
        displayName = CSTRING(zeusModuleJammer_displayName);
        author = ECSTRING(main,Author);
        category = QEGVAR(api,mission_setup); // "TRE", from the API addon
        icon = "\a3\Modules_F_Curator\Data\iconRadio_ca.paa";
        portrait = "\a3\Modules_F_Curator\Data\portraitRadio_ca.paa";

        function = QFUNC(zeusModuleJammer);
        functionPriority = 1;
        isGlobal = 1;
        isTriggerActivated = 0;
        curatorCanAttach = 1;
    };
};
