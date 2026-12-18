#define COMPONENT sys_signal
#define COMPONENT_BEAUTIFIED Signal
#include "\z\tre\addons\main\script_mod.hpp"

// #define DEBUG_MODE_FULL
// #define DISABLE_COMPILE_CACHE
// #define ENABLE_PERFORMANCE_COUNTERS

#ifdef DEBUG_ENABLED_SYS_SIGNAL
    #define DEBUG_MODE_FULL
#endif

#ifdef DEBUG_SETTINGS_SYS_SIGNAL
    #define DEBUG_SETTINGS DEBUG_SETTINGS_SYS_SIGNAL
#endif

#include "\z\tre\addons\main\script_macros.hpp"

// Ground cover around an antenna (tre::propagation::Clutter)
#define CLUTTER_OPEN        0
#define CLUTTER_SUBURBAN    1
#define CLUTTER_URBAN       2
#define CLUTTER_DENSE_URBAN 3
#define CLUTTER_TREES       4

// Radio noise environment, ITU-R P.372 categories (tre::propagation::NoiseEnvironment)
#define NOISE_QUIET_RURAL 0
#define NOISE_RURAL       1
#define NOISE_RESIDENTIAL 2
#define NOISE_CITY        3

// Buildings within BUILDING_RADIUS m make a place suburban, urban or dense urban
#define BUILDING_TYPES ["HOUSE", "BUILDING", "CHURCH", "CHAPEL", "BUNKER", "FORTRESS", "FUELSTATION", "HOSPITAL", "LIGHTHOUSE", "VIEW-TOWER", "WATERTOWER", "TRANSMITTER", "TOURISM", "RUIN"]
#define BUILDING_RADIUS 50
#define BUILDINGS_SUBURBAN 3
#define BUILDINGS_URBAN 10
#define BUILDINGS_DENSE_URBAN 25

// Classify the antenna locally, then measure woodland only towards the other antenna.
#define WOODLAND_RADIUS 30
#define WOODLAND_TREES 15
#define WOODLAND_MAX_DEPTH 240
#define WOODLAND_STEP 20
#define WOODLAND_SAMPLE_RADIUS 15
// Three trees in a 15 m disk is 80% of the local classification density.
#define WOODLAND_FULL_COUNT 3
// Canopy height (m) when no tree in a sample is 3 m or taller, as in fnc_getAntennaEnvironment
#define WOODLAND_DEFAULT_HEIGHT 15
#define WOODLAND_CACHE_MAX 1024

// Fewer buildings than this within NOISE_RADIUS m: quiet rural radio noise
#define NOISE_RADIUS 300
#define NOISE_RURAL_BUILDINGS 5

// Loss of a radio inside a closed vehicle, 3GPP TR 38.901 section 7.4.3.2: car penetration loss 9 dB, 20 dB for
// metallised vehicles (used for tanks and MRAPs); scaled by how closed the cabin is
#define VEHICLE_LOSS_CAR 9
#define VEHICLE_LOSS_ARMOR 20
#define CLOSED_CABIN_ATTENUATION 0.5

#define ENVIRONMENT_CACHE_TIME 5
#define ENVIRONMENT_CACHE_GRID 5
#define ENVIRONMENT_CACHE_MAX 20
