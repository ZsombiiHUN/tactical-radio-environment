#define COMPONENT sys_beacon
#define COMPONENT_BEAUTIFIED Emergency Beacons
#include "\z\tre\addons\main\script_mod.hpp"
#include "\z\tre\addons\main\script_macros.hpp"

#define GUARD_MHZ 243
#define BEACON_MW 500
#define BEACON_ITEM "TRE_EmergencyBeacon"
#define RECEIVER_ITEM "TRE_DirectionFinder"
#define BEACON_ANTENNA "ACRE_100CM_VHF_TNC"
#define DF_MIN -118
#define DF_MAX -38
#define PANEL_ID 843027
#define DF_STEPS 20
#define DF_LAYER (QGVAR(meter) call BIS_fnc_rscLayer)

