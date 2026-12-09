#define COMPONENT arsenal
#define COMPONENT_BEAUTIFIED Arsenal
#include "\z\tre\addons\main\script_mod.hpp"

// #define DEBUG_MODE_FULL
// #define DISABLE_COMPILE_CACHE
// #define ENABLE_PERFORMANCE_COUNTERS

#ifdef DEBUG_ENABLED_ARSENAL
    #define DEBUG_MODE_FULL
#endif

#ifdef DEBUG_SETTINGS_ARSENAL
    #define DEBUG_SETTINGS DEBUG_SETTINGS_ARSENAL
#endif

#include "\z\tre\addons\main\script_macros.hpp"

// Radio voice (tre_arsenalStats_voice)
#define VOICE_ANALOG 0
#define VOICE_ANALOG_DIGITAL 1
#define VOICE_DIGITAL 2

// How often the Virtual Arsenal's lists get the radio tooltips (s)
#define VANILLA_TOOLTIP_INTERVAL 0.25

// Control types of the Virtual Arsenal's item lists
#define CT_LISTBOX 5
#define CT_LISTNBOX 102

// Radio stats shown in the arsenals (fnc_statText, fnc_sortStatement)
#define STAT_FREQUENCY 0
#define STAT_POWER 1
#define STAT_RACK_POWER 2
#define STAT_RANGE_OPEN 3
#define STAT_RANGE_TOWN 4
#define STAT_RANGE_LEGACY 5
#define STAT_VOICE 6
#define STAT_COMPATIBLE 7
#define STAT_EXTERNAL_SPEAKER 8

// ACE Arsenal statements for a stat: its text, whether it is shown, its sort value
#define STAT_TEXT(id) QUOTE([ARR_2(id,_this select 1)] call FUNC(statText))
#define STAT_SHOWN(id) QUOTE(([ARR_2(id,_this select 1)] call FUNC(statText)) != '')
#define SORT_VALUE(id) QUOTE([ARR_2(id,_this select 0)] call FUNC(sortStatement))
