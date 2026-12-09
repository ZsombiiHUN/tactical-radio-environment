#include "script_component.hpp"

class CfgPatches {
    class ADDON {
        name = COMPONENT_NAME;
        units[] = {};
        weapons[] = {};
        requiredVersion = REQUIRED_VERSION;
        requiredAddons[] = {"tre_main", "tre_sys_core"};
        author = ECSTRING(main,Author);
        authors[] = {"TRE contributors"};
        url = ECSTRING(main,URL);
        VERSION_CONFIG;
    };
};

#include "CfgEventHandlers.hpp"
#include "ace_arsenal_stats.hpp"
#include "ace_arsenal_sorts.hpp"
