#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Retrieves a list of keys inside an TRE 2 hash or variable names defined in an object.
 * This function can be accessed through the macro HASH_KEYS.
 *
 * Arguments:
 * 0: TRE 2 Hash <HASH or OBJECT>
 *
 * Return Value:
 * Array of keys inside an TRE 2 Hash or object <ARRAY>
 *
 * Example:
 * keys = [acreHash] call tre_main_fnc_fastHashKeys
 * keys = [player] call tre_main_fnc_fastHashKeys
 *
 * Public: No
 */

(allVariables _this) select {!(isNil {_this getVariable _x})};
