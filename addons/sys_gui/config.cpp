#include "script_component.hpp"

class CfgPatches {
    class ADDON {
        name = COMPONENT_NAME;
        units[] = {};
        weapons[] = {};
        requiredVersion = REQUIRED_VERSION;
        requiredAddons[] = {"tre_sys_radio", "tre_sys_zeus"};
        author = ECSTRING(main,Author);
        authors[] = {"Jaynus", "Nou"};
        url = ECSTRING(main,URL);
        VERSION_CONFIG;
    };
};

#include "CfgEventHandlers.hpp"

class RscText;
class RscButton;
class RscPicture;
class RscStructuredText;
class RscPictureKeepAspect;
class RscControlsGroupNoScrollbars;

// Invisible button over a drawn knob or key (fnc_createDevicePanel)
class GVAR(deviceButton): RscButton {
    text = "";
    shadow = 0;
    borderSize = 0;
    colorBackground[] = {0, 0, 0, 0};
    colorBackgroundActive[] = {1, 0.85, 0.55, 0.06};
    colorBackgroundDisabled[] = {0, 0, 0, 0};
    colorFocused[] = {0, 0, 0, 0};
    colorShadow[] = {0, 0, 0, 0};
    colorBorder[] = {0, 0, 0, 0};
    soundEnter[] = {"", 0, 1};
    soundPush[] = {"", 0, 1};
    soundClick[] = {"", 0, 1};
    soundEscape[] = {"", 0, 1};
};

#include "RscTitles.hpp"
#include "RscInGameUI.hpp"
#include "CfgUIGrids.hpp"
