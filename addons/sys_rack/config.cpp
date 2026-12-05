#include "script_component.hpp"

class CfgPatches {
    class ADDON {
        name = COMPONENT_NAME;
        units[] = {};
        weapons[] = {};
        requiredVersion = REQUIRED_VERSION;
        requiredAddons[] = {"tre_main", "tre_sys_core", "tre_sys_antenna", "tre_sys_components", "tre_sys_data", "tre_sys_intercom", "tre_sys_sounds"}; // TODO: setup
        author = ECSTRING(main,Author);
        authors[] = {"Snippers", "TheMagnetar"};
        url = ECSTRING(main,URL);
        VERSION_CONFIG;
    };
};

PRELOAD_ADDONS;

#include "CfgEventHandlers.hpp"
#include "CfgVehicles.hpp"
#include "CfgAcreRacks.hpp"
