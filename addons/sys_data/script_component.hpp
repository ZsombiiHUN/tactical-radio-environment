#define COMPONENT sys_data
#define COMPONENT_BEAUTIFIED Data
#include "\z\tre\addons\main\script_mod.hpp"

// #define DEBUG_MODE_FULL
// #define DISABLE_COMPILE_CACHE
// #define ENABLE_PERFORMANCE_COUNTERS

#ifdef DEBUG_ENABLED_SYS_DATA
    #define DEBUG_MODE_FULL
#endif

#ifdef DEBUG_ENABLED_SYS_DATA
    #define DEBUG_SETTINGS DEBUG_SETTINGS_SYS_DATA
#endif

// Marks the channels of a radio in the data for a joining player (fnc_packRadioData)
#define CHANNEL_LIST "ACRE_CHANNELS"

// param, because the first slot of a list can be empty (unused connectors)
#define IS_SERIALIZEDHASH(array) (IS_ARRAY(array) && {(array param [ARR_2(0,"")]) isEqualTo "ACRE_HASH"})

#include "\z\tre\addons\main\script_macros.hpp"
