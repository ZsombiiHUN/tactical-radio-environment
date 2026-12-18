#include "script_component.hpp"

class CfgPatches {
    class ADDON {
        name = COMPONENT_NAME;
        units[] = {};
        weapons[] = {RADIO_WEAPON_LIST_STR(ACRE_PRC163)};
        requiredVersion = REQUIRED_VERSION;
        requiredAddons[] = {"tre_sys_radio", "tre_sys_antenna", "tre_sys_fonts"};
        author = ECSTRING(main,Author);
        authors[] = {"TRE contributors"};
        url = ECSTRING(main,URL);
        VERSION_CONFIG;
    };
};

PRELOAD_ADDONS;

#include "CfgEventHandlers.hpp"
#include "CfgWeapons.hpp"
#include "CfgAcreRadios.hpp"
#include "CfgVehicles.hpp"
#include "RscPanel.hpp"
