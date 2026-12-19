#define COMPONENT sys_prc163
#define COMPONENT_BEAUTIFIED AN/PRC-163
#include "\z\tre\addons\main\script_mod.hpp"

// #define DEBUG_MODE_FULL
// #define DISABLE_COMPILE_CACHE
// #define ENABLE_PERFORMANCE_COUNTERS

#ifdef DEBUG_ENABLED_SYS_PRC163
    #define DEBUG_MODE_FULL
#endif

#ifdef DEBUG_ENABLED_SYS_PRC163
    #define DEBUG_SETTINGS DEBUG_SETTINGS_SYS_PRC163
#endif

#include "\z\tre\addons\main\script_macros.hpp"
#include "\z\tre\addons\sys_components\script_acre_component_defines.hpp"

#define NAME_PRC163 AN/PRC-163

// Presets shared by both channels (L3Harris data sheet: 99 net presets)
#define PRESET_COUNT 99
// Positions of the preset selector: FP (front panel) plus 15 presets
#define SELECTOR_POSITIONS 15
// Number of channels (R/T) that receive at once, also CfgAcreComponents tre_receivers
#define RECEIVER_COUNT 2

// Receiver entry: [preset (zero-based), volume knob 0..1, ear -1/0/1, selector 0 = FP or preset 1-15, FP preset]
#define RX_CHANNEL 0
#define RX_VOLUME 1
#define RX_EAR 2
#define RX_SELECTOR 3
#define RX_FP 4

// Receiver key of fnc_filterTransmissions: one squelch state per channel
#define RECEIVER_KEY(radio,index) format ["%1#rx%2", radio, index]

// Receiver sensitivity: squelch level = SQUELCH_BASE + the channel's squelch setting (dBm)
#define SQUELCH_BASE -116
// Transmit power (mW)
#define POWER_LOS 5000

#define PANEL_IDD 31630
#define PANEL_DISPLAY (findDisplay PANEL_IDD)
#define IDC_ROW_FIRST 10
#define IDC_LCD_BACKLIGHT 38
#define IDC_LCD_VOLUME 39
#define IDC_LCD_METER 40
#define IDC_VOLUME_FRAME 41
#define IDC_METER_FRAME 42
#define IDC_LCD_GRID 43
// Hatch over the tabs not in focus: 44 and 45 for the two receivers, 46 for the module tab
#define IDC_HATCH_FIRST 44
