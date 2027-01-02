class CfgVehicles {
    // Zeus modules
    class Module_F;
    class GVAR(moduleRadioSetup): Module_F {
        scope = 1;
        scopeCurator = 2;
        displayName = CSTRING(moduleRadioSetup);
        author = ECSTRING(main,Author);
        category = QEGVAR(api,mission_setup); // "TRE", from the API addon
        icon = "\a3\Modules_F_Curator\Data\iconRadio_ca.paa";
        portrait = "\a3\Modules_F_Curator\Data\portraitRadio_ca.paa";

        function = QFUNC(moduleRadioSetup);
        functionPriority = 1;
        isGlobal = 1;
        isTriggerActivated = 0;
        curatorCanAttach = 1;
    };
    class GVAR(moduleRadioCheck): GVAR(moduleRadioSetup) {
        displayName = CSTRING(moduleRadioCheck);
        function = QFUNC(moduleRadioCheck);
    };
    class GVAR(moduleVehicleRadio): GVAR(moduleRadioSetup) {
        displayName = CSTRING(moduleVehicleRadio);
        function = QFUNC(moduleVehicleRadio);
    };
};
