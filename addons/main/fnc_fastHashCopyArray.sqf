#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Copies an array or an TRE hash entry inside an TRE 2 hash
 *
 * Arguments:
 * 0: TRE 2 Hash to be copied <HASH or ARRAY>
 *
 * Return Value:
 * Extracted array of values to be copied <ARRAY>
 *
 * Example:
 * [["foo1", "foo2"]] call tre_main_fnc_fastHashCopyArray
 * [acreHash] call tre_sys_core_fnc_fastHashCopyArray
 *
 * Public: No
 */

_this apply {
    if (IS_HASH(_x)) then {
        (_x call FUNC(fastHashCopy));
    } else {
        if (IS_ARRAY(_x)) then {
           (_x call FUNC(fastHashCopyArray));
        } else {
            _x;
        };
    };
};
