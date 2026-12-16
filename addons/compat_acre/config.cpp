#include "script_component.hpp"

class CfgPatches {
    class ADDON {
        name = COMPONENT_NAME;
        units[] = {};
        weapons[] = {};
        requiredVersion = REQUIRED_VERSION;
        requiredAddons[] = {
            "tre_main", "tre_api", "tre_ace_interact",
            "tre_sys_antenna", "tre_sys_attenuate", "tre_sys_bf888s", "tre_sys_components", "tre_sys_core", "tre_sys_data",
            "tre_sys_external", "tre_sys_fonts", "tre_sys_gestures", "tre_sys_godmode", "tre_sys_gsa", "tre_sys_gui",
            "tre_sys_intercom", "tre_sys_io", "tre_sys_list", "tre_sys_modes", "tre_sys_oe303", "tre_sys_prc117f",
            "tre_sys_prc148", "tre_sys_prc152", "tre_sys_prc343", "tre_sys_prc77", "tre_sys_rack", "tre_sys_radio",
            "tre_sys_rpc", "tre_sys_sem52sl", "tre_sys_sem70", "tre_sys_server", "tre_sys_signal", "tre_sys_signalmap",
            "tre_sys_sounds", "tre_sys_spectator", "tre_sys_zeus"
        };
        author = ECSTRING(main,Author);
        url = ECSTRING(main,URL);
        VERSION_CONFIG;
    };

    // ACRE2 addon names, so missions and mods that require them load with TRE
    ACRE_ALIAS(main);
    ACRE_ALIAS(api);
    ACRE_ALIAS(ace_interact);
    ACRE_ALIAS(sys_antenna);
    ACRE_ALIAS(sys_attenuate);
    ACRE_ALIAS(sys_bf888s);
    ACRE_ALIAS(sys_components);
    ACRE_ALIAS(sys_core);
    ACRE_ALIAS(sys_data);
    ACRE_ALIAS(sys_external);
    ACRE_ALIAS(sys_fonts);
    ACRE_ALIAS(sys_gestures);
    ACRE_ALIAS(sys_godmode);
    ACRE_ALIAS(sys_gsa);
    ACRE_ALIAS(sys_gui);
    ACRE_ALIAS(sys_intercom);
    ACRE_ALIAS(sys_io);
    ACRE_ALIAS(sys_list);
    ACRE_ALIAS(sys_modes);
    ACRE_ALIAS(sys_oe303);
    ACRE_ALIAS(sys_prc117f);
    ACRE_ALIAS(sys_prc148);
    ACRE_ALIAS(sys_prc152);
    ACRE_ALIAS(sys_prc343);
    ACRE_ALIAS(sys_prc77);
    ACRE_ALIAS(sys_rack);
    ACRE_ALIAS(sys_radio);
    ACRE_ALIAS(sys_rpc);
    ACRE_ALIAS(sys_sem52sl);
    ACRE_ALIAS(sys_sem70);
    ACRE_ALIAS(sys_server);
    ACRE_ALIAS(sys_signal);
    ACRE_ALIAS(sys_signalmap);
    ACRE_ALIAS(sys_sounds);
    ACRE_ALIAS(sys_spectator);
    ACRE_ALIAS(sys_zeus);
};

#include "CfgEventHandlers.hpp"
#include "CfgVehicles.hpp"

// TMF embeds these ACRE spectator controls in its spectator display.
class tre_sys_spectator_RscRadios;
class tre_sys_spectator_RscSpeaking;
class acre_sys_spectator_RscRadios: tre_sys_spectator_RscRadios {};
class acre_sys_spectator_RscSpeaking: tre_sys_spectator_RscSpeaking {};
