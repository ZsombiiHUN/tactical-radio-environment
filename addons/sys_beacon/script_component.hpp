#define COMPONENT sys_beacon
#define COMPONENT_BEAUTIFIED Emergency Beacons
#include "\z\tre\addons\main\script_mod.hpp"
#include "\z\tre\addons\main\script_macros.hpp"

#define GUARD_MHZ 243
#define HOMING_MHZ [121.5, 243]
#define BEACON_MW 500
#define BEACON_ITEM "TRE_EmergencyBeacon"
#define RECEIVER_WEAPON "TRE_DirectionFinder"
#define BEACON_ANTENNA "ACRE_100CM_VHF_TNC"
// Weakest and strongest signal the DF-2 shows (dBm), as 0 and 999
#define DF_MIN -128
#define DF_MAX -48
// Sensitivity of the analog radios that hear a beacon's tone, for the jamming (dBm)
#define RADIO_MIN -118
#define RADIO_MAX -38
// What the loops pick up in their silent direction, as power: 36 dB down
#define LOOP_LEAK 0.00025
// Buildings this close (m) throw signals back, and how many of them count
#define REFLECTION_RANGE 60
#define REFLECTION_COUNT 4
// MAX and MIN on the screen forget after this many seconds
#define MARK_TIME 6
#define PANEL_ID 843027
// A crashed vehicle and a dead body keep their beacon, other things lose it when they are destroyed
#define CAN_CARRY(obj) (alive (obj) || {(obj) isKindOf "AllVehicles"})
// Entry of a beacon: switched on, and not just dropped out on a weak battery
#define IS_SENDING(entry) ((entry) select 3 && {!((entry) select 7)})
// Batteries of mission beacons: seconds of signal and of silence, last part of its life in which one gets weak,
// longest life in minutes
#define BATTERY_GOOD (10 + random 20)
#define BATTERY_GAP (4 + random 8)
#define BATTERY_LOW 0.2
#define BATTERY_MAX 180
// What a Zeus asks of the server (fnc_zeusRequest), and the frequencies to choose from
#define ZEUS_OFF 0
#define ZEUS_ON 1
#define ZEUS_REMOVE 2
#define ZEUS_MHZ [[121.5, 243], [121.5], [243]]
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
// Screen of the DF-2: 128 by 60 pixels, letters as on the AN/PRC-163. With its margin it is 60 by 29.2 mm of 0.453 mm pixels
#define SCREEN_COLUMNS 132.41
#define SCREEN_ROWS 64.44
// The weapon shows the upper part of the texture (world.py, UI_V): the game draws letters as if it were square
#define SCREEN_PART 0.486667
#define DF_STEPS 30
#define LCD_INK [0.09, 0.1, 0.105, 0.9]
#define LCD_PAPER [[0.43, 0.475, 0.385, 1], [0.7, 0.77, 0.62, 1]]
#define IDC_LAMP 120
#define IDC_KNOB 121
#define IDC_VOLUME 300
#define IDC_ATT 301
#define IDC_BATTERY 302
#include "panelLayout.hpp"
