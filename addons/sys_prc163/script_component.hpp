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
// Display controls, in the order render writes them (panelLayout.hpp places them)
#define IDC_ROW_FIRST 10
#define IDC_CLOCK 10
#define IDC_CROSSBAND 11
#define IDC_TAB_FIRST 12
#define IDC_MODULE 14
#define IDC_EAR 15
#define IDC_WAVEFORM 16
#define IDC_CHANNEL 17
#define IDC_DIRECTION 18
#define IDC_VALUE_FIRST 19
#define IDC_LABEL_FIRST 24
#define IDC_SOFT_LEFT 29
#define IDC_MESSAGE 30
#define IDC_SOFT_RIGHT 31
#define IDC_BANNER 32
#define IDC_LINE_FIRST 33
#define IDC_LINE_LAST 37
#define IDC_LCD_BACKLIGHT 38
#define IDC_LCD_VOLUME 39
#define IDC_LCD_METER 40
#define IDC_VOLUME_FRAME 41
#define IDC_METER_FRAME 42
#define IDC_LCD_GRID 43
// Hatch over the tabs not in focus: 44 and 45 for the two receivers, 46 for the module tab
#define IDC_HATCH_FIRST 44
// PT/CT of each tab, right-aligned so the hatch between it and VULOS never depends on character widths
#define IDC_TAB_CRYPTO_FIRST 47
#define IDC_ROW_LAST 48
// Message row on the 160 x 96 glass grid: centred on the softkey row, or moved up while the banner below it is in use
#define LCD_MESSAGE_Y 80
#define LCD_MESSAGE_Y_BANNER 76

// Panel settings kept in the radio's data, so they travel with the radio and reach every machine:
// panelLight (0-2), panelZulu, panelLocked, zeroized
#define PANEL_STATE(radio,name,default) ([[radio, "getState", name] call EFUNC(sys_data,dataEvent)] param [0, default])
// Default backlight: high
#define LIGHT_DEFAULT 2
