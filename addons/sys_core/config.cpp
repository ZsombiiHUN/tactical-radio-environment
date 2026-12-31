#include "script_component.hpp"

class CfgPatches {
    class ADDON {
        name = COMPONENT_NAME;
        units[] = {};
        weapons[] = {};
        requiredVersion = REQUIRED_VERSION;
        requiredAddons[] = {"tre_main", "tre_sys_rpc", "tre_sys_data"};
        author = ECSTRING(main,Author);
        url = ECSTRING(main,URL);
        VERSION_CONFIG;
    };
};
#include "CfgEden.hpp"
#include "CfgEventHandlers.hpp"
#include "CfgSounds.hpp"
#include "CfgUserActions.hpp"
#include "CfgVehicles.hpp"

class CfgAcreWorlds {

};


// THIS IS A MASSIVE ANNOYING HACK BUT ITS THE ONLY RELIABLE WAY TO DO THIS
// AND NOT GET GRAPHICAL GLITCHES WITH FULLSCREEN IF THERE IS AN ERROR!
tooltipDelay = "call compile preprocessFileLineNumbers  ""z\tre\addons\sys_core\steam_boot.sqf""; 0;";
