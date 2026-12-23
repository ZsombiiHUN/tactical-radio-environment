#define COMPONENT sys_radio
#define COMPONENT_BEAUTIFIED Radio
#include "\z\tre\addons\main\script_mod.hpp"

// #define DEBUG_MODE_FULL
// #define DISABLE_COMPILE_CACHE
// #define ENABLE_PERFORMANCE_COUNTERS

#ifdef DEBUG_ENABLED_SYS_RADIO
    #define DEBUG_MODE_FULL
#endif

#ifdef DEBUG_ENABLED_SYS_RADIO
    #define DEBUG_SETTINGS DEBUG_SETTINGS_SYS_RADIO
#endif

#include "\z\tre\addons\main\script_macros.hpp"

#define RADIO(radioName,radioId) PREFIX_ItemRadio_##radioName##_##radioId

#define GET_UI_VAR(var1) uiNameSpace getVariable QUOTE(var1)
#define SET_UI_VAR(var1,var2) uiNamespace setVariable [QUOTE(var1), var2]

#include "\z\tre\addons\sys_intercom\script_acre_rackIntercom_defines.hpp"

// Receive squelch (fnc_updateReception): once open, the squelch closes only this many dB under its opening level...
#define RX_SQUELCH_HYSTERESIS 3
// ...and only after the signal has stayed under that level this long (s), so short dips do not chop the audio
#define RX_SQUELCH_HOLD 0.5

// Requests for a radio ID (fnc_monitorRadiosPFH): ask again after this many seconds without an answer...
#define RADIO_ID_TIMEOUT 15
// ...and this many seconds after the server said that all IDs of the type are taken
#define RADIO_ID_RETRY 30
