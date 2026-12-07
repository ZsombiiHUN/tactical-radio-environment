#define COMPONENT sys_jamming
#define COMPONENT_BEAUTIFIED Jamming
#include "\z\tre\addons\main\script_mod.hpp"

// #define DEBUG_MODE_FULL
// #define DISABLE_COMPILE_CACHE
// #define ENABLE_PERFORMANCE_COUNTERS

#ifdef DEBUG_ENABLED_SYS_JAMMING
    #define DEBUG_MODE_FULL
#endif

#ifdef DEBUG_SETTINGS_SYS_JAMMING
    #define DEBUG_SETTINGS DEBUG_SETTINGS_SYS_JAMMING
#endif

#include "\z\tre\addons\main\script_macros.hpp"

// Jammer entry (fnc_addJammer): object, power (W), band [min, max] (MHz), sides it does not affect (-1: the owner's
// side, resolved when it is added), on, antenna height above the object's top (m, -1: automatic)
#define JAMMER_OBJECT 0
#define JAMMER_POWER 1
#define JAMMER_BAND 2
#define JAMMER_SIDES 3
#define JAMMER_ON 4
#define JAMMER_HEIGHT 5

// Defaults of the modules, a barrage jammer on a radio tower (tre_jamming_test checks the range rule of issue #15
// with these values; keep them in step with that test)
#define JAMMER_DEFAULT_POWER 2000
#define JAMMER_DEFAULT_BAND [30, 88]
// Antenna above the top of the jammer object when no height is given
#define JAMMER_ANTENNA_ABOVE_TOP 1

// Receiver channel width (MHz, tre::propagation::kChannelBandwidthMHz)
#define CHANNEL_BANDWIDTH 0.025
// Level used for "no jamming" (dBm)
#define JAM_NONE -1000

// Jamming level per receiving radio: recomputed after JAM_CACHE_TIME s, or when the radio moved JAM_CACHE_MOVE m,
// changed frequency or the jammers changed
#define JAM_CACHE_TIME 2
#define JAM_CACHE_MOVE 25

// Jammers fade out over the last JAM_FADE_PART of the cut-off distance, by up to JAM_FADE_DB, instead of stopping
// at the cut-off
#define JAM_FADE_PART 0.2
#define JAM_FADE_DB 40

// Idle receiver noise (squelch held open by jamming): update interval, and how far (dB) the noise floor has to be
// above the squelch for the full hiss
#define NOISE_INTERVAL 0.5
#define NOISE_FULL_ABOVE_SQUELCH 6
// Radios that received a transmission within this many seconds are busy (no idle noise)
#define NOISE_RECEIVE_HOLD 1

// Server: drop jammers whose object was deleted, every so many seconds
#define CLEANUP_INTERVAL 30

#define TRE_SOUND_VEHICLE_SPEAKER 10
