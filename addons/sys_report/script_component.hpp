#define COMPONENT sys_report
#define COMPONENT_BEAUTIFIED Radio Report
#include "\z\tre\addons\main\script_mod.hpp"

// #define DEBUG_MODE_FULL
// #define DISABLE_COMPILE_CACHE

#ifdef DEBUG_ENABLED_SYS_REPORT
    #define DEBUG_MODE_FULL
#endif

#ifdef DEBUG_SETTINGS_SYS_REPORT
    #define DEBUG_SETTINGS DEBUG_SETTINGS_SYS_REPORT
#endif

#include "\z\tre\addons\main\script_macros.hpp"

// Layout of the report's lines, read by tools/compare_reports.py
#define REPORT_FORMAT 1
// Signals are calculated in the background: the first moments of a transmission say nothing
#define SETTLE_TIME 0.4
// Each transmission is checked this often, but never more than one of them in a frame
#define CHECK_INTERVAL 0.5
// The player's own radios are read once for all transmissions
#define RECEIVERS_MAX_AGE 1
#define MAX_ENTRIES 40
// A stop message that never came must not keep a transmission open for ever
#define MAX_DURATION 180

// Recorded transmission
#define ENTRY_KIND 0
#define ENTRY_TIME 1
#define ENTRY_DURATION 2
#define ENTRY_TX 3
#define ENTRY_TX_DATA 4
#define ENTRY_DISTANCE 5
#define ENTRY_RX 6
#define ENTRY_RX_DATA 7
#define ENTRY_CODES 8
#define ENTRY_DBM 9
#define ENTRY_START 10
#define ENTRY_CLOCK 11

// Channel as plain, checked values (fnc_readChannel)
#define CHANNEL_MODE 0
#define CHANNEL_FREQUENCY 1
#define CHANNEL_MODULATION 2
#define CHANNEL_ENCRYPTED 3
#define CHANNEL_KEY 4
#define CHANNEL_RATE 5
#define CHANNEL_TONE 6
#define CHANNEL_POWER 7
#define NO_VALUE "none"
