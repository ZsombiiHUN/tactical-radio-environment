#define COMPONENT compat_acre
#define COMPONENT_BEAUTIFIED ACRE2 Compatibility
#include "\z\tre\addons\main\script_mod.hpp"

#ifdef DEBUG_ENABLED_COMPAT_ACRE
    #define DEBUG_MODE_FULL
#endif

#ifdef DEBUG_SETTINGS_COMPAT_ACRE
    #define DEBUG_SETTINGS DEBUG_SETTINGS_COMPAT_ACRE
#endif

#include "\z\tre\addons\main\script_macros.hpp"

// ACRE2 addon name alias, loads the matching TRE component
#define ACRE_ALIAS(component) class DOUBLES(acre,component) { \
    name = QUOTE(DOUBLES(tre,component)); \
    units[] = {}; \
    weapons[] = {}; \
    requiredVersion = REQUIRED_VERSION; \
    requiredAddons[] = {QUOTE(DOUBLES(tre,component))}; \
    author = ECSTRING(main,Author); \
    treAlias = 1; \
}
