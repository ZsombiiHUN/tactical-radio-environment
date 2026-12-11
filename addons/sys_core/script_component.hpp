#define COMPONENT sys_core
#define COMPONENT_BEAUTIFIED Core
#include "\z\tre\addons\main\script_mod.hpp"

// #define USE_DEBUG_EXTENSIONS
// #define DEBUG_MODE_FULL
// #define DISABLE_COMPILE_CACHE
// #define ENABLE_PERFORMANCE_COUNTERS

#ifdef DEBUG_ENABLED_SYS_CORE
    #define DEBUG_MODE_FULL
#endif

#ifdef DEBUG_SETTINGS_SYS_CORE
    #define DEBUG_SETTINGS DEBUG_SETTINGS_SYS_CORE
#endif

#include "\z\tre\addons\main\script_macros.hpp"

// tre::dsp::RadioModel::vehicleSpeaker (RadioVoice.h): loudspeaker of a vehicle radio rack
#define TRE_SOUND_VEHICLE_SPEAKER 10

#include "\z\tre\addons\sys_components\script_acre_component_defines.hpp"

#define ACRE_REVEAL_AMOUNT 1.6

#define MAX_DIRECT_RANGE 300
#define NEAR_RADIO_RANGE 150
// Seconds to wait for a speaker who still looks unconscious to show up awake (fnc_remoteStartSpeaking)
#define PENDING_START_TIMEOUT 3

#define ZEUS_INTERFACE_DISPLAY 312

// Radio background (fnc_radioBackgroundPFH): update interval (s), length of ACE's ear ringing sound (s, deafness.ogg
// is 10.9 s), highest gain that makes up for a quiet game (earplugs, low effects volume)
#define RADIO_BACKGROUND_INTERVAL 0.25
#define RADIO_BACKGROUND_EAR_RINGING 11
#define RADIO_BACKGROUND_MAX_GAIN 10

#define ROPE_HELPER QGVAR(connectorHelper)
