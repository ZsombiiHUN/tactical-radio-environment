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

// Jammer entry (fnc_addJammer, checked by fnc_validateJammer): object, power (W), band [min, max] (MHz), sides it does
// not affect, on, antenna height above the object's top (m, -1: automatic), follow the owner (true: the sides are
// those of whoever is in or carries the object now, JAMMER_SIDES when nobody is)
#define JAMMER_OBJECT 0
#define JAMMER_POWER 1
#define JAMMER_BAND 2
#define JAMMER_SIDES 3
#define JAMMER_ON 4
#define JAMMER_HEIGHT 5
#define JAMMER_FOLLOW_OWNER 6
#define JAMMER_ENTRY_SIZE 7

// Accepted values (fnc_validateJammer, on the adding machine and again on the server)
#define JAMMER_POWER_MIN 1
#define JAMMER_POWER_MAX 100000
#define JAMMER_BAND_LOWEST 1
#define JAMMER_BAND_HIGHEST 10000
#define JAMMER_HEIGHT_MAX 200
#define JAMMER_SIDES_MAX 8

// Server: requests of one client (fnc_changeJammers) per REQUEST_WINDOW s, and global jammers one client may own
#define REQUEST_WINDOW 10
#define REQUEST_MAX 30
#define OWNED_MAX 32
// Owner ID of the server (remoteExecutedOwner, clientOwner)
#define SERVER_OWNER 2
// Zeus module: seconds to wait for the server's answer
#define ZEUS_ANSWER_TIMEOUT 10
// Who may add global jammers from a client (setting tre_sys_jamming_clientJammers)
#define CLIENT_JAMMERS_ANYONE 0
#define CLIENT_JAMMERS_ZEUS_ADMIN 1
#define CLIENT_JAMMERS_NOBODY 2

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

// Jammers further than the cut-off distance are not computed; the extension fades them out before it
// (tre::propagation::cutoffFadeDbm)

// Cache entries of radios not asked about for this many seconds are dropped (fnc_cleanup)
#define JAM_CACHE_FORGET 60

// Idle receiver noise (squelch held open by jamming): update interval, and how far (dB) the noise floor has to be
// above the squelch for the full hiss
#define NOISE_INTERVAL 0.5
#define NOISE_FULL_ABOVE_SQUELCH 6
// Radios that received a transmission within this many seconds are busy (no idle noise)
#define NOISE_RECEIVE_HOLD 1

// Every machine: drop jammers whose object was deleted and old cache entries, every so many seconds
#define CLEANUP_INTERVAL 30

#define TRE_SOUND_VEHICLE_SPEAKER 10
