#include "script_component.hpp"

class CfgPatches {
    class ADDON {
        name = COMPONENT_NAME;
        units[] = {QGVAR(moduleJammer), QGVAR(zeusModuleJammer)};
        weapons[] = {};
        requiredVersion = REQUIRED_VERSION;
        requiredAddons[] = {"tre_main", "tre_sys_core", "tre_sys_data", "tre_sys_rpc", "tre_sys_signal", "tre_sys_components", "tre_sys_radio", "tre_sys_rack", "tre_api"};
        author = ECSTRING(main,Author);
        url = ECSTRING(main,URL);
        VERSION_CONFIG;
    };
};

// Clients change global jammers only through fnc_serverRequest, which checks every request (missions that whitelist
// remote execution in their description.ext have to list it there too)
class CfgRemoteExec {
    class Functions {
        class DFUNC(serverRequest) {
            allowedTargets = 2;
            jip = 0;
        };
        class DFUNC(requestRefused) {
            allowedTargets = 1;
            jip = 0;
        };
    };
};

#include "CfgEventHandlers.hpp"
#include "CfgVehicles.hpp"
