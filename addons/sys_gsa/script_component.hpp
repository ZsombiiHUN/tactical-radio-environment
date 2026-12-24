#define COMPONENT sys_gsa
#define COMPONENT_BEAUTIFIED Ground Spike Antenna
#include "\z\tre\addons\main\script_mod.hpp"

// #define DEBUG_MODE_FULL
// #define DISABLE_COMPILE_CACHE
// #define ENABLE_PERFORMANCE_COUNTERS

#ifdef DEBUG_ENABLED_SYS_GSA
    #define DEBUG_MODE_FULL
#endif

#ifdef DEBUG_SETTINGS_SYS_GSA
    #define DEBUG_SETTINGS DEBUG_SETTINGS_SYS_GSA
#endif

#define ANTENNA_MAXDISTANCE 10.0
#define MAST_Z_OFFSET 2.3
#define RADIO_MISSING_CHECKS 5  // one per second

// Antenna masts carried as a backpack
#define MAST_BASE_CLASS TRE_OE254
#define MAST_DISTANCE 2         // in front of the unit (m)
#define MAST_REACH 5            // for connecting and packing (m)
#define MAST_SPACING 3          // between two masts (m)
#define MAST_MIN_NORMAL 0.93    // steepest ground, about 21 degrees: the guy ropes still reach it
#define MAST_ROPE_BELOW 1.6     // how far the ropes of the model go on below the base (m)
#define MAST_STAKE_LEAN 0.577    // guy stakes at 60 degrees, facing away from the mast
#define PREVIEW_DARK 2          // brightness of the light from which on lines are hard to see: 3 at dusk, 0.2 at night
#define PREVIEW_SPOTS 48        // places to look at for a free spot: 8 directions, every 2 m up to 12 m
#define MAST_HELPER_DISTANCE 6
#define MAST_HELPER_FACTOR 0.6

#include "\z\tre\addons\main\script_macros.hpp"
#include "\z\tre\addons\sys_components\script_acre_component_defines.hpp"
