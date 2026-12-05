#define COMPONENT sys_io
#define COMPONENT_BEAUTIFIED Input/Output
#include "\idi\acre\addons\main\script_mod.hpp"

// #define DEBUG_MODE_FULL
// #define DISABLE_COMPILE_CACHE
// #define ENABLE_PERFORMANCE_COUNTERS

#ifdef DEBUG_ENABLED_SYS_IO
    #define DEBUG_MODE_FULL
#endif

#ifdef DEBUG_SETTINGS_SYS_IO
    #define DEBUG_SETTINGS DEBUG_SETTINGS_SYS_IO
#endif

#include "\idi\acre\addons\main\script_macros.hpp"

// Messages per "send" extension call
#define MAX_SEND_BATCH 100
// Messages kept while the extension queue is full
#define MAX_OUTBOX 4096
// "send" return code: extension queue full
#define SEND_QUEUE_FULL -2
