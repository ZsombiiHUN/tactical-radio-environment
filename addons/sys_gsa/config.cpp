#include "script_component.hpp"

class CfgPatches {
    class ADDON {
        name = COMPONENT_NAME;
        units[] = {"vhf30108Item", "vhf30108spike", "TRE_OE254", "TRE_OE254_Bag"};
        weapons[] = {"ACRE_VHF30108", "ACRE_VHF30108SPIKE", "ACRE_VHF30108MAST"};
        requiredVersion = REQUIRED_VERSION;
        requiredAddons[] = {"tre_main", "tre_sys_core"};
        author = ECSTRING(main,Author);
        authors[] = {"TheMagnetar", "Raspu", "RanTa"};
        url = ECSTRING(main,URL);
        VERSION_CONFIG;
    };
};

#include "CfgEventHandlers.hpp"
// Skeleton of worn models. Binarized models carry it themselves, but models packed as they are (releases are built
// without Arma 3 Tools) take it from the config: without it the backpack would not follow the soldier.
#include "data\oe254\model.cfg"
#include "CfgVehicles.hpp"
#include "CfgWeapons.hpp"
