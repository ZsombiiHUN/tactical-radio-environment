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

#include "\z\tre\addons\main\script_macros.hpp"
#include "\z\tre\addons\sys_components\script_acre_component_defines.hpp"
