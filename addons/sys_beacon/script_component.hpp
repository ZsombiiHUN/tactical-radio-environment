#define COMPONENT sys_beacon
#define COMPONENT_BEAUTIFIED Emergency Beacons
#include "\z\tre\addons\main\script_mod.hpp"
#include "\z\tre\addons\main\script_macros.hpp"

#define GUARD_MHZ 243
#define HOMING_MHZ [121.5, 243]
#define BEACON_MW 500
#define BEACON_ITEM "TRE_EmergencyBeacon"
#define RECEIVER_ITEM "TRE_DirectionFinder"
#define BEACON_ANTENNA "ACRE_100CM_VHF_TNC"
#define DF_MIN -118
#define DF_MAX -38
#define PANEL_ID 843027
// Rescue beacon, positions of the mode knob: off, homing on 121.5 and 243 MHz, satellite only, both
#define MODE_OFF 0
#define MODE_2BCN 1
#define MODE_406 2
#define MODE_3BCN 3
#define MODE_NAMES ["OFF", "2-BCN", "406", "3-BCN"]
#define SENDS_HOMING(mode) ((mode) in [MODE_2BCN, MODE_3BCN])
#define SENDS_406(mode) ((mode) in [MODE_406, MODE_3BCN])
// The knob leaves OFF after the mouse was held for this many seconds
#define KNOB_HOLD 1
// A 406 MHz message every so many seconds, as real beacons do. The map keeps the last position for ALERT_KEEP s
#define ALERT_INTERVAL 50
#define ALERT_KEEP 600
// The lamp repeats its blinking every LAMP_PERIOD s
#define LAMP_PERIOD 3
// Screen of the DF-2: 128 by 60 pixels, letters as on the AN/PRC-163
#define DF_STEPS 30
#define LCD_INK [0.09, 0.1, 0.105, 0.9]
#define LCD_PAPER [[0.43, 0.475, 0.385, 1], [0.7, 0.77, 0.62, 1]]
#define IDC_LAMP 120
#define IDC_KNOB 121
#include "panelLayout.hpp"
#define DF_LAYER (QGVAR(meter) call BIS_fnc_rscLayer)

