#include "script_component.hpp"

class CfgPatches {
    class ADDON {
        name = COMPONENT_NAME;
        units[] = {"ACRE_radioSupplyCrate"};
        weapons[] = {};
        requiredVersion = REQUIRED_VERSION;
        requiredAddons[] = {"tre_main", "tre_sys_core", "tre_sys_antenna", "tre_sys_components", "tre_sys_data", "tre_sys_sounds", "tre_sys_external"};
        author = ECSTRING(main,Author);
        authors[] = {"Jaynus", "Nou", "RanTa"};
        url = ECSTRING(main,URL);
        VERSION_CONFIG;
    };
};

PRELOAD_ADDONS;

#include "Cfg3DEN.hpp"
#include "CfgVehicles.hpp"
#include "CfgEventHandlers.hpp"
