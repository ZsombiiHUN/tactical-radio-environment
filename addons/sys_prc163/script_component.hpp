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
// Display: 232 by 133 pixels, like the real one. A small letter is 5 by 7 in a cell of 6 by 12 (font TRE_LCD),
// a large one 8 by 11 in a cell of 9 by 18 (TRE_LCDL). gui\fnc_render.sqf has the position of every text.
#define LCD_WIDTH 232
#define LCD_HEIGHT 133
#define LCD_INK 0.09, 0.1, 0.105, 0.9
#define LCD_PAPER 0.8, 0.84, 0.76, 1
// Display controls
#define IDC_LCD_BACKLIGHT 10
#define IDC_LCD_FRAME 11
#define IDC_LCD_VOLUME 12
#define IDC_LCD_METER 13
#define IDC_LCD_CURSOR 14
#define IDC_LCD_TRACK 15
#define IDC_LCD_THUMB 16
#define IDC_LCD_GRID 17
#define IDC_DIRECTION 18
#define IDC_CLOCK 20
#define IDC_CROSSBAND 21
#define IDC_SOFT_LEFT 22
#define IDC_MESSAGE 23
#define IDC_SOFT_RIGHT 24
#define IDC_BANNER 25
// HOME page
#define IDC_TAB_CRYPTO_FIRST 30
#define IDC_EAR 32
#define IDC_WAVEFORM 33
#define IDC_CHANNEL 34
#define IDC_VALUE_FIRST 35
#define IDC_LABEL_FIRST 40
// Other pages and menus: title bar, five rows with a value on the right, one large entry
#define IDC_TITLE 50
#define IDC_CORNER 51
#define IDC_LINE_FIRST 52
#define IDC_LINE_VALUE_FIRST 57
#define IDC_ENTRY 62
#define LCD_ROWS 5
// Pictures of the two knobs, one for every position (data\knobs)
#define IDC_KNOB_VOLUME 63
#define IDC_KNOB_PRESET 64

// Panel settings kept in the radio's data, so they travel with the radio and reach every machine:
// panelLight (0-2), panelZulu, panelLocked, zeroized
#define PANEL_STATE(radio,name,default) ([[radio, "getState", name] call EFUNC(sys_data,dataEvent)] param [0, default])
// Default backlight: high
#define LIGHT_DEFAULT 2
