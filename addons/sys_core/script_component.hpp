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

// Seconds between two signal samples of a talker on one receiving radio (fnc_processRadioSpeaker): four passes of the
// speaking loop, which runs every 0.06 s
#define SIGNAL_SAMPLE_PERIOD 0.24

// PTT key index of receiver 0 of the active multi-channel radio; receiver n is PTT_KEY_RECEIVER - n
// (fnc_handleMultiPttKeyPress)
#define PTT_KEY_RECEIVER -3
#define RECEIVER_PTT_KEYS 2

#include "\z\tre\addons\sys_components\script_acre_component_defines.hpp"

#define ACRE_REVEAL_AMOUNT 1.6

// AI hearing players talk (fnc_monitorAiPFH and fnc_aiHearing*). Levels are A-weighted dB.
// Speech at 1 m for the selectable voice levels 0.1 (whisper) ... 1.3 (yell). Normal 60 dBA and loud ~70-74 dBA
// follow measured speech data, a shout is ~80-85 dBA, a whisper ~30-40 dBA.
#define AI_HEARING_VOICE_LEVELS [[0.1, 40], [0.4, 50], [0.7, 60], [1.0, 70], [1.3, 82]]
// Extra outdoor loss on top of spherical spreading (air absorption, soft ground, turbulence), capped
#define AI_HEARING_EXCESS_PER_M 0.02
#define AI_HEARING_EXCESS_MAX 10
// Terrain between talker and AI: path only grazes the ground / goes through a hill
#define AI_HEARING_TERRAIN_GRAZING_LOSS 6
#define AI_HEARING_TERRAIN_LOSS 18
// Raise both ends this much (m) to tell a grazing path from a hill
#define AI_HEARING_TERRAIN_CLEARANCE 2
// Each wall surface the sound passes (a building is usually two), capped
#define AI_HEARING_WALL_LOSS 10
#define AI_HEARING_WALLS_MAX 40
#define AI_HEARING_RAY_HITS 6
// Fully closed vehicle cabin (attenuation value 0.5 and up)
#define AI_HEARING_CABIN_LOSS 25
// Background noise: quiet rural day / night, inside a running vehicle, running vehicle at 1 m outside
#define AI_HEARING_DAY_NOISE 35
#define AI_HEARING_NIGHT_NOISE 30
#define AI_HEARING_ENGINE_INSIDE 80
#define AI_HEARING_ENGINE_OUTSIDE 90
// Masking from gunfire and explosions: level at 1 m over the masking window, window length (s).
// Shot level is for audibleFire 35 (rifle) and scales with the ammo's audibleFire and the suppressor.
#define AI_HEARING_SHOT_LEVEL 115
#define AI_HEARING_SHOT_HOLD 2
#define AI_HEARING_BLAST_LEVEL 130
#define AI_HEARING_BLAST_HOLD 3
// Ignore shots further than this from the player (m), and keep at most this many events
#define AI_HEARING_EVENT_RANGE 2000
#define AI_HEARING_EVENT_MAX 64
// Detection: chance per check is 50 % at SNR_MID, rising/falling by SNR_SLOPE dB per e-fold
#define AI_HEARING_SNR_MID 3
#define AI_HEARING_SNR_SLOPE 2
// Below this SNR the AI isn't checked at all (chance < 0.5 %); at SNR_SURE the full reveal amount is given
#define AI_HEARING_SNR_MIN -8
#define AI_HEARING_SNR_SURE 15
// Quietest background used to size the search radius, and the radius cap (m)
#define AI_HEARING_NOISE_FLOOR_MIN 25
#define AI_HEARING_MAX_RANGE 300
// Weakest reveal (vague position); same AI again after COOLDOWN s, or sooner if the amount rises by STEP
#define AI_HEARING_REVEAL_MIN 0.3
#define AI_HEARING_REVEAL_COOLDOWN 15
#define AI_HEARING_REVEAL_STEP 0.4

// Radio volume on a lowered headset (fnc_headsetVolume)
#define LOWERED_HEADSET_VOLUME 0.15

// Talker's head closer than this (m) to a spectator's first-person camera on them counts as "inside their head"
// (fnc_processDirectSpeaker). Eye camera to "head" bone is ~0.1-0.2 m. Kept small because cameraOn is the whole
// vehicle for crew, and neighbouring seats (helicopter benches) can put two heads ~0.5 m apart.
#define FIRST_PERSON_SPECTATE_DISTANCE 0.3

#define MAX_DIRECT_RANGE 300
#define NEAR_RADIO_RANGE 150
// Seconds to wait for a speaker who still looks unconscious to show up awake (fnc_remoteStartSpeaking)
#define PENDING_START_TIMEOUT 3

#define ZEUS_INTERFACE_DISPLAY 312

// Radio background (fnc_radioBackgroundPFH): update interval (s), highest gain that makes up for a quiet game (earplugs,
// low effects volume), time the sound of a closing map or inventory takes (s)
#define RADIO_BACKGROUND_INTERVAL 0.25
#define RADIO_BACKGROUND_INTERFACE_TAIL 1.5
#define RADIO_BACKGROUND_MAX_GAIN 10

#define ROPE_HELPER QGVAR(connectorHelper)
