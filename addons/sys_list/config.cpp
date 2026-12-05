#include "script_component.hpp"

class CfgPatches {
    class ADDON {
        name = COMPONENT_NAME;
        units[] = {};
        weapons[] = {};
        requiredVersion = REQUIRED_VERSION;
        requiredAddons[] = {"tre_main", "tre_sys_core", "tre_sys_fonts"};
        author = ECSTRING(main,Author);
        url = ECSTRING(main,URL);
        VERSION_CONFIG;
    };
};

#include "list_dialog.hpp"
#include "CfgEventHandlers.hpp"
#include "CfgUIGrids.hpp"
