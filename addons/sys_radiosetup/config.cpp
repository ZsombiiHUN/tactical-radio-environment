#include "script_component.hpp"

class CfgPatches {
    class ADDON {
        name = COMPONENT_NAME;
        units[] = {QGVAR(moduleRadioSetup), QGVAR(moduleRadioCheck), QGVAR(moduleVehicleRadio)};
        weapons[] = {};
        requiredVersion = REQUIRED_VERSION;
        requiredAddons[] = {"tre_sys_core", "tre_sys_data", "tre_sys_radio", "tre_sys_rack", "tre_sys_jamming", "tre_api"};
        author = ECSTRING(main,Author);
        url = ECSTRING(main,URL);
        VERSION_CONFIG;
    };
};
#include "CfgEventHandlers.hpp"
#include "CfgVehicles.hpp"

// Missions that whitelist remote execution in their description.ext have to list these there too
class CfgRemoteExec {
    class Functions {
        class DFUNC(serverRequest) {
            allowedTargets = 2;
            jip = 0;
        };
        class DFUNC(applySetup) {
            allowedTargets = 1;
            jip = 0;
        };
        class DFUNC(sendCheck): DFUNC(applySetup) {};
        class DFUNC(showCheck): DFUNC(applySetup) {};
        class DFUNC(showResult): DFUNC(applySetup) {};
        class DFUNC(sendPresets): DFUNC(applySetup) {};
        class DFUNC(takePresets): DFUNC(applySetup) {};
    };
};

// Several players can be marked, with Ctrl and Shift
class RscListBox;
class GVAR(playerList): RscListBox {
    style = 48; // ST_MULTI + LB_MULTI
};
