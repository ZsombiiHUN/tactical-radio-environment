#include "script_component.hpp"

class CfgPatches {
    class ADDON {
        name = COMPONENT_NAME;
        units[] = {};
        weapons[] = {};
        requiredVersion = REQUIRED_VERSION;
        requiredAddons[] = {"tre_sys_core", "tre_sys_attenuate", "tre_sys_sounds", "tre_sys_gui"};
        author = ECSTRING(main,Author);
        authors[] = {"TheMagnetar", "Jonpas", "Snippers"};
        url = ECSTRING(main,URL);
        VERSION_CONFIG;
    };
};

#include "CfgVehicles.hpp"
#include "CfgEventHandlers.hpp"

#include "DialogDefines.hpp"
#include "vic3_dialogClasses.hpp"
#include "vic3_intercomDialogs.hpp"
