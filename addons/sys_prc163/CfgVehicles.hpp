class CfgVehicles {
    class NATO_Box_Base;
    // Radios add themselves to the TRE radio supply crate (config classes merge across addons)
    class ACRE_RadioSupplyCrate: NATO_Box_Base {
        class TransportItems {
            MACRO_ADDITEM(ACRE_PRC163,10);
        };
    };
};
