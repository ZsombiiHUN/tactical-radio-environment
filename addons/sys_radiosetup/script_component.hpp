#define COMPONENT sys_radiosetup
#define COMPONENT_BEAUTIFIED Radio Setup
#include "\z\tre\addons\main\script_mod.hpp"

// #define USE_DEBUG_EXTENSIONS
// #define DEBUG_MODE_FULL
// #define DISABLE_COMPILE_CACHE
// #define ENABLE_PERFORMANCE_COUNTERS

#ifdef DEBUG_ENABLED_SYS_RADIOSETUP
    #define DEBUG_MODE_FULL
#endif

#ifdef DEBUG_SETTINGS_SYS_RADIOSETUP
    #define DEBUG_SETTINGS DEBUG_SETTINGS_SYS_RADIOSETUP
#endif

#include "\z\tre\addons\main\script_macros.hpp"


// Radio setup (fnc_openSetup). A row is [radio class, channel, who, ear, channel name]
#define SERVER_OWNER 2
#define MAX_ROWS 4
#define NO_CHANGE -1
#define NAME_LENGTH 16

#define WHO_ALL 0
#define WHO_LEADERS 1
#define WHO_MEMBERS 2

#define EAR_KEEP -2
#define EAR_LEFT -1
#define EAR_BOTH 0
#define EAR_RIGHT 1
#define EAR_SPLIT 2 // AN/PRC-163: M1 left, M2 right

#define MODE_GIVE 0
#define MODE_TUNE 1
#define MODE_REPLACE 2

// Radios a setup changes: the player's own, not those of racks
#define CARRIED_RADIOS(unit) (([unit] call EFUNC(sys_core,getGear)) select {_x call EFUNC(sys_radio,isUniqueRadio)})
#define BASE_RADIO(id) ([id] call EFUNC(sys_radio,getRadioBaseClassname))

#define TEMPLATES_KEY "tre_zeus_radio_setups"

#define IDC_WHO 101
#define IDC_PLAYERS 102
#define IDC_COUNT 103
#define IDC_COPY 104
#define IDC_MODE 110
#define IDC_KEEP 111
#define IDC_KEYS 112
#define IDC_NOTIFY 113
#define IDC_TEMPLATE 120
#define IDC_TEMPLATE_NAME 121
#define IDC_TEMPLATE_SAVE 122
#define IDC_TEMPLATE_DELETE 123
#define IDC_FORGET 130
#define IDC_APPLY 131
#define IDC_CANCEL 132
#define IDC_SUMMARY 133
// The window of the radio check
#define IDC_CHECK_BACK 140
#define IDC_CHECK_TITLE 141
#define IDC_CHECK_GROUP 142
#define IDC_CHECK_TEXT 143
#define IDC_CHECK_CLOSE 144
// Controls of a row: IDC_ROW(row) + one of these
#define IDC_ROW(row) (200 + 20 * (row))
#define ROW_RADIO 0
#define ROW_CHANNEL 1
#define ROW_SECOND 2
#define ROW_WHO 3
#define ROW_EAR 4
#define ROW_GROUP 5
#define ROW_NAME 6
#define ROW_CARD 7
#define ROW_NUMBER 8
#define ROW_PICTURE 9
#define ROW_LABEL_CHANNEL 10
#define ROW_LABEL_SECOND 11
#define ROW_LABEL_WHO 12
#define ROW_LABEL_EAR 13
#define ROW_LABEL_GROUP 14
#define ROW_LABEL_NAME 15

// Colours of the window. The accent is the menu colour each player chose in the game options
#define COLOR_WINDOW [0.07, 0.07, 0.07, 0.96]
#define COLOR_PANEL [1, 1, 1, 0.05]
#define COLOR_PANEL_EMPTY [1, 1, 1, 0.02]
#define COLOR_FIELD [0, 0, 0, 0.45]
#define COLOR_BUTTON [1, 1, 1, 0.1]
#define COLOR_LABEL [1, 1, 1, 0.55]
#define COLOR_ACCENT [profileNamespace getVariable ["GUI_BCG_RGB_R", 0.13], profileNamespace getVariable ["GUI_BCG_RGB_G", 0.54], profileNamespace getVariable ["GUI_BCG_RGB_B", 0.21], 0.9]

#define CHECK_DISPLAY (uiNamespace getVariable [QGVAR(checkDisplay), displayNull])
#define SETUP_DISPLAY (uiNamespace getVariable [QGVAR(setupDisplay), displayNull])
